// The model constants and decoding are adapted from the anira project's
// Real-Time Neural Inference Workshop, Apache 2.0
// (https://github.com/anira-project/realtime-inference-workshop), which follows
// Google's MediaPipe. Changed for WebcamPoseToOsc: runs synchronously on ONNX
// Runtime instead of streaming through anira, outputs depth, detects less often
// while a hand is tracked, and drops duplicate hands. The depth scale, the region
// around a tracked hand and the gesture inputs follow MediaPipe's own source
// (https://github.com/google-ai-edge/mediapipe), Apache 2.0, more closely.
#include "HandTracker.h"

#include <functional>
#include <iterator>
#include <numbers>
#include <stdexcept>

namespace wpo
{

namespace
{
constexpr int detectorSize = 192;
constexpr int numAnchors = 2016;
constexpr int valuesPerAnchor = 18;  // box (4), then 7 keypoints (x, y)
constexpr int landmarkSize = 224;

constexpr float minDetectionScore = 0.5f;
constexpr float minPresence = 0.5f;
constexpr float minGestureScore = 0.5f;
constexpr float palmOverlapLimit = 0.3f;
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

/** The rotation that would make from -> to point straight up. */
float rotationFromUpright (Vec2 from, Vec2 to)
{
    return std::numbers::pi_v<float> * 0.5f - std::atan2 (-(to.y - from.y), to.x - from.x);
}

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

void checkSize (std::span<const float> tensor, std::size_t expected)
{
    if (tensor.size() != expected)
        throw std::runtime_error ("Unexpected tensor size in a hand tracking model");
}
}  // namespace

HandTracker::HandTracker (const Models& models)
    : palmDetector (models.palmDetector, 2),
      landmarkModel (models.landmarks, 2),
      gestureEmbedder (models.gestureEmbedder, 1),
      gestureClassifier (models.gestureClassifier, 1),
      anchors (makeAnchors())
{
    checkSize (palmDetector.input (0), detectorSize * detectorSize * 3);
    checkSize (palmDetector.output (0), numAnchors * valuesPerAnchor);
    checkSize (palmDetector.output (1), numAnchors);
    checkSize (landmarkModel.input (0), landmarkSize * landmarkSize * 3);
    checkSize (landmarkModel.output (0), numHandLandmarks * 3);
    checkSize (landmarkModel.output (1), 1);
    checkSize (landmarkModel.output (2), 1);
    checkSize (landmarkModel.output (3), numHandLandmarks * 3);
    checkSize (gestureEmbedder.input (0), numHandLandmarks * 3);
    checkSize (gestureEmbedder.input (1), 1);
    checkSize (gestureEmbedder.input (2), numHandLandmarks * 3);
    checkSize (gestureClassifier.input (0), gestureEmbedder.output (0).size());
    checkSize (gestureClassifier.output (0), gestureNames.size());
}

/** The detector predicts relative to these points: 2 per cell of a 24 x 24 grid, then 6 per cell of 12 x 12. */
std::vector<Vec2> HandTracker::makeAnchors()
{
    std::vector<Vec2> result;
    result.reserve (numAnchors);

    for (const auto [cells, perCell] : { std::pair { 24, 2 }, std::pair { 12, 6 } })
        for (int y = 0; y < cells; ++y)
            for (int x = 0; x < cells; ++x)
                for (int i = 0; i < perCell; ++i)
                    result.push_back ({ (static_cast<float> (x) + 0.5f) / static_cast<float> (cells),
                                        (static_cast<float> (y) + 0.5f) / static_cast<float> (cells) });

    return result;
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
    // Fit the whole frame into the detector's square input, padding the short side.
    const auto width = static_cast<float> (frame.width), height = static_cast<float> (frame.height);
    const float side = std::max (width, height);
    const Vec2 padding { (side - width) * 0.5f, (side - height) * 0.5f };
    const auto toFrame = Affine2D().translated (padding.x, padding.y)
                                   .scaled (static_cast<float> (detectorSize) / side)
                                   .inverted();

    sampleToTensor (frame, toFrame, detectorSize, palmDetector.input (0).data());
    palmDetector.run();

    auto numTracked = std::count_if (slots.begin(), slots.end(), [] (auto& slot) { return slot.has_value(); });

    for (const auto& palm : decodePalms (side, padding, limit))
    {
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

std::vector<HandTracker::Region> HandTracker::decodePalms (float side, Vec2 padding, int limit) const
{
    const auto boxes = palmDetector.output (0);
    const auto scores = palmDetector.output (1);

    std::vector<std::pair<float, std::size_t>> candidates;

    for (std::size_t i = 0; i < scores.size(); ++i)
        if (const float score = 1.0f / (1.0f + std::exp (-std::clamp (scores[i], -100.0f, 100.0f))); score >= minDetectionScore)
            candidates.emplace_back (score, i);

    std::sort (candidates.begin(), candidates.end(), std::greater<>());

    std::vector<Rect> kept;
    std::vector<Region> regions;

    for (const auto& [score, index] : candidates)
    {
        if (static_cast<int> (regions.size()) >= limit)
            break;

        const auto values = boxes.subspan (index * valuesPerAnchor, valuesPerAnchor);
        const auto anchor = anchors[index];

        // Positions relative to the anchor -> frame pixels.
        const auto point = [&] (std::size_t offset) -> Vec2
        {
            return { (values[offset] / detectorSize + anchor.x) * side - padding.x,
                     (values[offset + 1] / detectorSize + anchor.y) * side - padding.y };
        };

        const auto centre = point (0);
        const float width = values[2] / detectorSize * side, height = values[3] / detectorSize * side;
        const Rect box { centre.x - width * 0.5f, centre.y - height * 0.5f, width, height };

        if (std::any_of (kept.begin(), kept.end(), [&box] (auto& other) { return intersectionOverUnion (box, other) > palmOverlapLimit; }))
            continue;

        // Keypoint 0 is the wrist, keypoint 2 the middle finger's knuckle. Grow the
        // palm towards the fingers to cover the whole hand.
        const float rotation = rotationFromUpright (point (4), point (8));
        kept.push_back (box);
        regions.push_back ({ shiftAlongHand (centre, rotation, -0.5f * height), std::max (width, height) * 2.6f, rotation });
    }

    return regions;
}

std::optional<TrackedHand> HandTracker::trackHand (const Frame& frame, Region& region)
{
    constexpr auto cropSize = static_cast<float> (landmarkSize);
    const auto cropToFrame = Affine2D().translated (-region.centre.x, -region.centre.y)
                                       .rotated (-region.rotation)
                                       .scaled (cropSize / region.size)
                                       .translated (cropSize * 0.5f, cropSize * 0.5f)
                                       .inverted();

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
HandTracker::Region HandTracker::regionAround (const std::array<Landmark, numHandLandmarks>& pixels)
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
