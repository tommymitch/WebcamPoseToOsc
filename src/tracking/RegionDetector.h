#pragma once

#include "Geometry.h"
#include "OnnxModel.h"

#include <utility>

namespace wpo
{

/** Finds palms, people or faces in a whole frame. MediaPipe's detectors all work
    alike: they predict a box and some keypoints relative to a grid of anchors. */
class RegionDetector
{
public:
    struct Config
    {
        int inputSize = 0;                       // width and height of the model's input
        float inputLow = 0.0f;                   // what black is in the input; white is 1
        std::vector<std::pair<int, int>> grids;  // cells per side, anchors per cell
        int numKeypoints = 0;
    };

    /** In frame pixels. */
    struct Detection
    {
        Rect box;
        std::vector<Vec2> keypoints;
    };

    RegionDetector (std::span<const std::byte> model, Config config);

    /** The most confident detections that don't overlap, best first. */
    std::vector<Detection> detect (const Frame& frame, int limit);

private:
    const Config config;
    OnnxModel model;
    std::vector<Vec2> anchors;
};

}  // namespace wpo
