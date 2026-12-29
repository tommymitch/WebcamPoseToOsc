// Adapted from the anira project's Real-Time Neural Inference Workshop, Apache 2.0
// (https://github.com/anira-project/realtime-inference-workshop), which follows
// Google's MediaPipe. Changed for WebcamPoseToOsc: works for palms, people and faces.
#include "RegionDetector.h"

#include <functional>

namespace wpo
{

namespace
{
constexpr float minScore = 0.5f;
constexpr float overlapLimit = 0.3f;
constexpr std::size_t boxValues = 4;
}  // namespace

RegionDetector::RegionDetector (std::span<const std::byte> modelBytes, Config configToUse)
    : config (std::move (configToUse)),
      model (modelBytes, 2)
{
    for (const auto& [cells, perCell] : config.grids)
        for (int y = 0; y < cells; ++y)
            for (int x = 0; x < cells; ++x)
                for (int i = 0; i < perCell; ++i)
                    anchors.push_back ({ (static_cast<float> (x) + 0.5f) / static_cast<float> (cells),
                                         (static_cast<float> (y) + 0.5f) / static_cast<float> (cells) });

    const auto size = static_cast<std::size_t> (config.inputSize);
    checkTensorSize (model.input (0), size * size * 3);
    checkTensorSize (model.output (0), anchors.size() * (boxValues + static_cast<std::size_t> (config.numKeypoints) * 2));
    checkTensorSize (model.output (1), anchors.size());
}

std::vector<RegionDetector::Detection> RegionDetector::detect (const Frame& frame, int limit)
{
    // Fit the whole frame into the model's square input, padding the short side.
    const auto width = static_cast<float> (frame.width), height = static_cast<float> (frame.height);
    const auto inputSize = static_cast<float> (config.inputSize);
    const float side = std::max (width, height);
    const Vec2 padding { (side - width) * 0.5f, (side - height) * 0.5f };
    const auto toFrame = Affine2D().translated (padding.x, padding.y).scaled (inputSize / side).inverted();

    sampleToTensor (frame, toFrame, config.inputSize, model.input (0).data(), config.inputLow);
    model.run();

    const auto scores = model.output (1);
    std::vector<std::pair<float, std::size_t>> candidates;

    for (std::size_t i = 0; i < scores.size(); ++i)
        if (const float score = sigmoid (scores[i]); score >= minScore)
            candidates.emplace_back (score, i);

    std::sort (candidates.begin(), candidates.end(), std::greater<>());

    const auto valuesPerAnchor = boxValues + static_cast<std::size_t> (config.numKeypoints) * 2;
    std::vector<Detection> detections;

    for (const auto& [score, index] : candidates)
    {
        if (static_cast<int> (detections.size()) >= limit)
            break;

        const auto values = model.output (0).subspan (index * valuesPerAnchor, valuesPerAnchor);

        // Positions relative to the anchor -> frame pixels.
        const auto point = [&, anchor = anchors[index]] (std::size_t offset) -> Vec2
        {
            return { (values[offset] / inputSize + anchor.x) * side - padding.x,
                     (values[offset + 1] / inputSize + anchor.y) * side - padding.y };
        };

        const auto centre = point (0);
        const float boxWidth = values[2] / inputSize * side, boxHeight = values[3] / inputSize * side;
        Detection detection { { centre.x - boxWidth * 0.5f, centre.y - boxHeight * 0.5f, boxWidth, boxHeight }, {} };

        if (std::any_of (detections.begin(), detections.end(), [&detection] (auto& other)
            { return intersectionOverUnion (detection.box, other.box) > overlapLimit; }))
            continue;

        for (std::size_t i = boxValues; i < valuesPerAnchor; i += 2)
            detection.keypoints.push_back (point (i));

        detections.push_back (std::move (detection));
    }

    return detections;
}

}  // namespace wpo
