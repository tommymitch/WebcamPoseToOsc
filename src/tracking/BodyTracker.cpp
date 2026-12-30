// Follows the pose landmarker of Google's MediaPipe, Apache 2.0
// (https://github.com/google-ai-edge/mediapipe).
#include "BodyTracker.h"

namespace wpo
{

namespace
{
constexpr int landmarkSize = 256;
constexpr std::size_t numModelLandmarks = 39;  // the body's 33, then helpers for tracking
constexpr std::size_t valuesPerLandmark = 5;   // x, y, z, visibility, presence
constexpr int heatmapSize = 64;
constexpr int heatmapRadius = 3;
constexpr float minHeatmapConfidence = 0.5f;
constexpr float minPresence = 0.5f;

// As in MediaPipe, with speed in region sizes per second.
constexpr float regionMinCutoffHz = 0.01f, regionCutoffPerSpeed = 10.0f;

// Helper landmarks: the middle of the hips, and a point as far from it as a circle
// around the whole body.
constexpr std::size_t bodyCentre = 33, bodyEdge = 34;

Region regionAround (Vec2 centre, Vec2 edge)
{
    const float radius = std::hypot (edge.x - centre.x, edge.y - centre.y);
    return { centre, radius * 2.0f * 1.25f, rotationFromUpright (centre, edge) };
}
}  // namespace

BodyTracker::BodyTracker (const Models& models)
    : detector (models.detector, { .inputSize = 224, .inputLow = -1.0f, .grids = { { 28, 2 }, { 14, 2 }, { 7, 6 } }, .numKeypoints = 4 }),
      landmarkModel (models.landmarks, 2)
{
    checkTensorSize (landmarkModel.input (0), landmarkSize * landmarkSize * 3);
    checkTensorSize (landmarkModel.output (0), numModelLandmarks * valuesPerLandmark);
    checkTensorSize (landmarkModel.output (1), 1);
    checkTensorSize (landmarkModel.output (3), heatmapSize * heatmapSize * numModelLandmarks);
}

void BodyTracker::process (const Frame& frame, TrackingResult& result)
{
    if (! frame.isValid())
        return;

    if (frame.width != std::exchange (frameWidth, frame.width) || frame.height != std::exchange (frameHeight, frame.height))
        reset();

    if (! region)
        for (const auto& person : detector.detect (frame, 1))
            region = regionAround (person.keypoints[0], person.keypoints[1]);

    if (region)
        result.body = track (frame);

    if (! result.body)
        reset();
}

std::optional<TrackedBody> BodyTracker::track (const Frame& frame)
{
    if (! (region->size > 1.0f))
        return {};

    const auto cropToFrame = region->cropToFrame (landmarkSize);
    sampleToTensor (frame, cropToFrame, landmarkSize, landmarkModel.input (0).data());
    landmarkModel.run();

    TrackedBody body;
    body.confidence = landmarkModel.output (1)[0];

    if (! (body.confidence >= minPresence))
        return {};

    const auto raw = landmarkModel.output (0);
    const auto width = static_cast<float> (frame.width), height = static_cast<float> (frame.height);

    const auto position = [&] (std::size_t i)
    {
        return cropToFrame.transform (refine ({ raw[i * valuesPerLandmark], raw[i * valuesPerLandmark + 1] }, i));
    };

    for (std::size_t i = 0; i < body.landmarks.size(); ++i)
    {
        const auto p = position (i);
        const float z = raw[i * valuesPerLandmark + 2] * region->size / static_cast<float> (landmarkSize);
        body.landmarks[i] = { p.x / width, p.y / height, z / width };
        body.visibility[i] = sigmoid (raw[i * valuesPerLandmark + 3]);
    }

    updateRegion (position (bodyCentre), position (bodyEdge), frame.timeSeconds);
    return body;
}

void BodyTracker::updateRegion (Vec2 centre, Vec2 edge, double timeSeconds)
{
    const bool isNew = regionTime < 0.0;
    const auto seconds = static_cast<float> (timeSeconds - regionTime);
    const OneEuroFilter::Settings settings { regionMinCutoffHz, regionCutoffPerSpeed / region->size };
    regionTime = timeSeconds;
    std::size_t i = 0;

    for (float* value : { &centre.x, &centre.y, &edge.x, &edge.y })
    {
        auto& filter = regionFilters[i++];

        if (isNew)
            filter.reset (*value);
        else
            *value = filter.process (*value, seconds, settings);
    }

    region = regionAround (centre, edge);
}

Vec2 BodyTracker::refine (Vec2 point, std::size_t landmark) const
{
    constexpr float scale = static_cast<float> (heatmapSize) / static_cast<float> (landmarkSize);
    const int column = static_cast<int> (std::floor (point.x * scale)), row = static_cast<int> (std::floor (point.y * scale));

    if (column < 0 || column >= heatmapSize || row < 0 || row >= heatmapSize)
        return point;

    const auto heatmap = landmarkModel.output (3);
    float sum = 0.0f, best = 0.0f;
    Vec2 weighted;

    for (int y = std::max (0, row - heatmapRadius); y <= std::min (heatmapSize - 1, row + heatmapRadius); ++y)
    {
        for (int x = std::max (0, column - heatmapRadius); x <= std::min (heatmapSize - 1, column + heatmapRadius); ++x)
        {
            const float confidence = sigmoid (heatmap[static_cast<std::size_t> (y * heatmapSize + x) * numModelLandmarks + landmark]);
            sum += confidence;
            best = std::max (best, confidence);
            weighted.x += static_cast<float> (x) * confidence;
            weighted.y += static_cast<float> (y) * confidence;
        }
    }

    if (best < minHeatmapConfidence)
        return point;

    return { weighted.x / sum / scale, weighted.y / sum / scale };
}

}  // namespace wpo
