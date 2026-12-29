#pragma once

#include "RegionDetector.h"
#include "Tracker.h"

#include <atomic>
#include <optional>

namespace wpo
{

/** MediaPipe's hand chain: palm detector, 21 landmarks per hand, gesture.
    Each frame is tracked to completion, so a result always belongs to its frame. */
class HandTracker final : public Tracker
{
public:
    static constexpr int maxHands = 4;

    /** ONNX files in memory. They are only read during construction. */
    struct Models
    {
        std::span<const std::byte> palmDetector, landmarks, gestureEmbedder, gestureClassifier;
    };

    /** Throws if a model cannot be loaded. */
    explicit HandTracker (const Models& models);

    TrackingKind getKind() const override { return TrackingKind::hands; }
    void process (const Frame& frame, TrackingResult& result) override;
    void reset() override;

    /** 1 to maxHands. Callable from any thread. */
    void setNumHands (int newNumHands) { numHands = std::clamp (newNumHands, 1, maxHands); }

private:
    using Slots = std::array<std::optional<Region>, maxHands>;

    static Region regionAround (const std::array<Landmark, numHandLandmarks>& pixels);

    void detect (const Frame& frame, int limit);
    std::optional<TrackedHand> trackHand (const Frame& frame, Region& region);
    void recogniseGesture (const std::array<Landmark, numHandLandmarks>& pixels, float cropRotation,
                           float handedness, TrackedHand& hand);
    void removeDuplicates (std::vector<TrackedHand>& hands);

    RegionDetector palmDetector;
    OnnxModel landmarkModel, gestureEmbedder, gestureClassifier;

    std::atomic<int> numHands { 2 };
    Slots slots;  // where each tracked hand is expected in the next frame
    int framesSinceDetection = 0;
    int frameWidth = 0, frameHeight = 0;
};

}  // namespace wpo
