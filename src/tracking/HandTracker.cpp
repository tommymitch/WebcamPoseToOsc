// The model constants and decoding are adapted from the anira project's
// Real-Time Neural Inference Workshop, Apache 2.0
// (https://github.com/anira-project/realtime-inference-workshop), which follows
// Google's MediaPipe. Changed for WebcamPoseToOsc: runs synchronously on ONNX
// Runtime instead of streaming through anira, outputs depth, detects less often
// while a hand is tracked, and drops duplicate hands. The depth scale, the region
// around a tracked hand and the gesture inputs follow MediaPipe's own source
// (https://github.com/google-ai-edge/mediapipe), Apache 2.0, more closely.
#include "HandTracker.h"

#include <iterator>

namespace wpo
{

namespace
{
constexpr int landmarkSize = 224;

constexpr float minPresence = 0.5f;
constexpr float minGestureScore = 0.5f;
constexpr float sameHandOverlap = 0.5f;

// The palm detector is the slowest model. With one hand already tracked, looking
// for another this often is enough.
constexpr int detectionInterval = 5;

constexpr int wrist = 0, indexKnuckle = 5, middleKnuckle = 9, ringKnuckle = 13;

// The model's depth is this much smaller than its x and y.
constexpr float depthScale = 0.4f;

// The palm and lower finger joints. Fingertips are left out of a hand's region,
// as they would make it jump about.
constexpr std::array<std::size_t, 12> steadyLandmarks { 0, 1, 2, 3, 5, 6, 9, 10, 13, 14, 17, 18 };

constexpr std::array gestureNames { "None", "Closed_Fist", "Open_Palm", "Pointing_Up",
                                    "Thumb_Down", "Thumb_Up", "Victory", "ILoveYou" };

Vec2 shiftAlongHand (Vec2 centre, float rotation, float distance)
{
    return { centre.x - std::sin (rotation) * distance, centre.y + std::cos (rotation) * distance };
}

Rect boundsOf (const std::array<Landmark, numHandLandmarks>& points)
{
    const auto [minX, maxX] = std::minmax_element (points.begin(), points.end(), [] (auto& a, auto& b) { return a.x < b.x; });
    const auto [minY, maxY] = std::minmax_element (points.begin(), points.end(), [] (auto& a, auto& b) { return a.y < b.y; });
    return { minX->x, minY->y, maxX->x - minX->x, maxY->y - minY->y };
}

/** Puts the wrist at the origin and scales the hand to unit size. */
void normaliseForEmbedder (const std::array<Landmark, numHandLandmarks>& points, std::span<float> dest)
{
    const auto bounds = boundsOf (points);
    const float scale = std::max (bounds.width, bounds.height) + 1.0e-5f;
    const auto origin = points[wrist];

    for (std::size_t i = 0; i < points.size(); ++i)
    {
        dest[i * 3] = (points[i].x - origin.x) / scale;
        dest[i * 3 + 1] = (points[i].y - origin.y) / scale;
        dest[i * 3 + 2] = (points[i].z - origin.z) / scale;
    }
}

}  // namespace

HandTracker::HandTracker (const Models& models)
    : palmDetector (models.palmDetector, { .inputSize = 192, .grids = { { 24, 2 }, { 12, 6 } }, .numKeypoints = 7 }),
      landmarkModel (models.landmarks, 2),
      gestureEmbedder (models.gestureEmbedder, 1),
      gestureClassifier (models.gestureClassifier, 1)
{
    checkTensorSize (landmarkModel.input (0), landmarkSize * landmarkSize * 3);
    checkTensorSize (landmarkModel.output (0), numHandLandmarks * 3);
    checkTensorSize (landmarkModel.output (1), 1);
    checkTensorSize (landmarkModel.output (2), 1);
    checkTensorSize (landmarkModel.output (3), numHandLandmarks * 3);
    checkTensorSize (gestureEmbedder.input (0), numHandLandmarks * 3);
    checkTensorSize (gestureEmbedder.input (1), 1);
    checkTensorSize (gestureEmbedder.input (2), numHandLandmarks * 3);
    checkTensorSize (gestureClassifier.input (0), gestureEmbedder.output (0).size());
    checkTensorSize (gestureClassifier.output (0), gestureNames.size());
}

void HandTracker::reset()
{
    slots = {};
    framesSinceDetection = detectionInterval;
}

void HandTracker::process (const Frame& frame, TrackingResult& result)
{
    if (! frame.isValid())
        return;

    if (frame.width != frameWidth || frame.height != frameHeight)
    {
        reset();
        frameWidth = frame.width;
        frameHeight = frame.height;
    }

    const int limit = numHands;
    int numTracked = 0;

    for (auto& slot : slots)
        if (slot && ++numTracked > limit)
            slot.reset();

    ++framesSinceDetection;

    if (numTracked == 0 || (numTracked < limit && framesSinceDetection >= detectionInterval))
    {
        detect (frame, limit);
        framesSinceDetection = 0;
    }

    std::vector<TrackedHand> hands;

    for (std::size_t i = 0; i < slots.size(); ++i)
    {
        if (! slots[i])
            continue;

        if (auto hand = trackHand (frame, *slots[i]))
        {
            hand->id = static_cast<int> (i);
            hands.push_back (std::move (*hand));
        }
        else
        {
            slots[i].reset();
            framesSinceDetection = detectionInterval;  // look for it again straight away
        }
    }

    removeDuplicates (hands);
    std::move (hands.begin(), hands.end(), std::back_inserter (result.hands));
}

void HandTracker::detect (const Frame& frame, int limit)
{
    auto numTracked = std::count_if (slots.begin(), slots.end(), [] (auto& slot) { return slot.has_value(); });

    for (const auto& detection : palmDetector.detect (frame, limit))
    {
        // Keypoint 0 is the wrist, keypoint 2 the middle finger's knuckle. Grow the
        // palm towards the fingers to cover the whole hand.
        const auto& box = detection.box;
        const float rotation = rotationFromUpright (detection.keypoints[0], detection.keypoints[2]);
        const Region palm { shiftAlongHand ({ box.x + box.width * 0.5f, box.y + box.height * 0.5f }, rotation, -0.5f * box.height),
                            std::max (box.width, box.height) * 2.6f,
                            rotation };

        // The two kinds of region differ in size, so overlap alone would miss some matches.
        const bool alreadyTracked = std::any_of (slots.begin(), slots.end(), [&palm] (auto& slot)
        {
            return slot && (intersectionOverUnion (palm.bounds(), slot->bounds()) > sameHandOverlap
                            || slot->bounds().contains (palm.centre));
        });

        if (alreadyTracked || numTracked >= limit)
            continue;

        *std::find_if (slots.begin(), slots.end(), [] (auto& slot) { return ! slot; }) = palm;
        ++numTracked;
    }
}

std::optional<TrackedHand> HandTracker::trackHand (const Frame& frame, Region& region)
{
    constexpr auto cropSize = static_cast<float> (landmarkSize);
    const auto cropToFrame = region.cropToFrame (landmarkSize);

    sampleToTensor (frame, cropToFrame, landmarkSize, landmarkModel.input (0).data());
    landmarkModel.run();

    const float presence = landmarkModel.output (1)[0];

    if (! (presence >= minPresence))
        return {};

    const auto raw = landmarkModel.output (0);
    const auto width = static_cast<float> (frame.width), height = static_cast<float> (frame.height);

    TrackedHand hand;
    std::array<Landmark, numHandLandmarks> pixels;

    for (std::size_t i = 0; i < pixels.size(); ++i)
    {
        const auto p = cropToFrame.transform ({ raw[i * 3], raw[i * 3 + 1] });
        pixels[i] = { p.x, p.y, raw[i * 3 + 2] / depthScale * region.size / cropSize };
        hand.landmarks[i] = { p.x / width, p.y / height, pixels[i].z / width };
    }

    const float cropRotation = region.rotation;
    region = regionAround (pixels);

    if (! (region.size > 1.0f))
        return {};

    const float handedness = landmarkModel.output (2)[0];
    hand.isRight = handedness > 0.5f;
    hand.confidence = presence;
    recogniseGesture (pixels, cropRotation, handedness, hand);
    return hand;
}

/** Where to look for a hand in the next frame. */
Region HandTracker::regionAround (const std::array<Landmark, numHandLandmarks>& pixels)
{
    const auto& middle = pixels[middleKnuckle];
    const Vec2 knuckles { ((pixels[indexKnuckle].x + pixels[ringKnuckle].x) * 0.5f + middle.x) * 0.5f,
                          ((pixels[indexKnuckle].y + pixels[ringKnuckle].y) * 0.5f + middle.y) * 0.5f };
    const float rotation = rotationFromUpright ({ pixels[wrist].x, pixels[wrist].y }, knuckles);

    // Measure the box along the hand's own axes.
    const auto toUpright = Affine2D().rotated (-rotation);
    Vec2 low = toUpright.transform ({ pixels[wrist].x, pixels[wrist].y }), high = low;

    for (const auto index : steadyLandmarks)
    {
        const auto p = toUpright.transform ({ pixels[index].x, pixels[index].y });
        low = { std::min (low.x, p.x), std::min (low.y, p.y) };
        high = { std::max (high.x, p.x), std::max (high.y, p.y) };
    }

    const float width = high.x - low.x, height = high.y - low.y;
    const auto centre = toUpright.inverted().transform ({ (low.x + high.x) * 0.5f, (low.y + high.y) * 0.5f });
    return { shiftAlongHand (centre, rotation, -0.1f * height), std::max (width, height) * 2.0f, rotation };
}

void HandTracker::recogniseGesture (const std::array<Landmark, numHandLandmarks>& pixels, float cropRotation,
                                    float handedness, TrackedHand& hand)
{
    // The same landmarks in metres. They are upright like the crop: turn them back to
    // the hand's real angle, which tells a thumb up from a thumb down.
    const auto rawWorld = landmarkModel.output (3);
    const auto toFrameAngle = Affine2D().rotated (cropRotation);
    std::array<Landmark, numHandLandmarks> world;

    for (std::size_t i = 0; i < world.size(); ++i)
    {
        const auto p = toFrameAngle.transform ({ rawWorld[i * 3], rawWorld[i * 3 + 1] });
        world[i] = { p.x, p.y, rawWorld[i * 3 + 2] };
    }

    normaliseForEmbedder (pixels, gestureEmbedder.input (0));
    gestureEmbedder.input (1)[0] = handedness;
    normaliseForEmbedder (world, gestureEmbedder.input (2));
    gestureEmbedder.run();

    const auto embedding = gestureEmbedder.output (0);
    std::copy (embedding.begin(), embedding.end(), gestureClassifier.input (0).begin());
    gestureClassifier.run();

    const auto scores = gestureClassifier.output (0);
    const auto best = static_cast<std::size_t> (std::max_element (scores.begin(), scores.end()) - scores.begin());

    if (best != 0 && scores[best] >= minGestureScore)
    {
        hand.gesture = gestureNames[best];
        hand.gestureScore = scores[best];
    }
}

/** Two regions can drift onto the same hand: keep the more confident one. */
void HandTracker::removeDuplicates (std::vector<TrackedHand>& hands)
{
    std::stable_sort (hands.begin(), hands.end(), [] (auto& a, auto& b) { return a.confidence > b.confidence; });

    for (std::size_t i = 0; i < hands.size(); ++i)
    {
        for (std::size_t j = hands.size(); --j > i;)
        {
            if (intersectionOverUnion (boundsOf (hands[i].landmarks), boundsOf (hands[j].landmarks)) > sameHandOverlap
                && hands[i].isRight == hands[j].isRight)
            {
                slots[static_cast<std::size_t> (hands[j].id)].reset();
                hands.erase (hands.begin() + static_cast<std::ptrdiff_t> (j));
            }
        }
    }

    std::sort (hands.begin(), hands.end(), [] (auto& a, auto& b) { return a.id < b.id; });
}

}  // namespace wpo
