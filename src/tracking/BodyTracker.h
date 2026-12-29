#pragma once

#include "RegionDetector.h"
#include "Tracker.h"

#include <optional>

namespace wpo
{

/** MediaPipe's pose chain: person detector, then 33 landmarks. Tracks one person. */
class BodyTracker final : public Tracker
{
public:
    /** ONNX files in memory. They are only read during construction. */
    struct Models
    {
        std::span<const std::byte> detector, landmarks;
    };

    /** Throws if a model cannot be loaded. */
    explicit BodyTracker (const Models& models);

    TrackingKind getKind() const override { return TrackingKind::body; }
    void process (const Frame& frame, TrackingResult& result) override;
    void reset() override { region.reset(); }

private:
    std::optional<TrackedBody> track (const Frame& frame);

    /** Moves a point to where the heatmap says it is, if the heatmap is sure. */
    Vec2 refine (Vec2 point, std::size_t landmark) const;

    RegionDetector detector;
    OnnxModel landmarkModel;
    std::optional<Region> region;  // where the person is expected in the next frame
    int frameWidth = 0, frameHeight = 0;
};

}  // namespace wpo
