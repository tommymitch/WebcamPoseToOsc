#pragma once

#include "RegionDetector.h"
#include "Tracker.h"

#include <optional>

namespace wpo
{

/** MediaPipe's face chain: face detector, 478 landmarks, 52 expression values.
    Tracks one face. */
class FaceTracker final : public Tracker
{
public:
    /** ONNX files in memory. They are only read during construction. */
    struct Models
    {
        std::span<const std::byte> detector, landmarks, expressions;
    };

    /** Throws if a model cannot be loaded. */
    explicit FaceTracker (const Models& models);

    TrackingKind getKind() const override { return TrackingKind::face; }
    void process (const Frame& frame, TrackingResult& result) override;
    void reset() override { region.reset(); }

private:
    std::optional<TrackedFace> track (const Frame& frame);

    RegionDetector detector;
    OnnxModel landmarkModel, expressionModel;
    std::optional<Region> region;  // where the face is expected in the next frame
    int frameWidth = 0, frameHeight = 0;
};

}  // namespace wpo
