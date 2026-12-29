#pragma once

#include "Geometry.h"
#include "OnnxModel.h"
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

    void process (const Frame& frame, TrackingResult& result) override;
    void reset() override;

    /** 1 to maxHands. Callable from any thread. */
    void setNumHands (int newNumHands) { numHands = std::clamp (newNumHands, 1, maxHands); }

private:
    /** A rotated square in frame pixels, turned so the hand points up inside it. */
    struct Region
    {
        Vec2 centre;
        float size = 0.0f;
        float rotation = 0.0f;

        Rect bounds() const { return { centre.x - size * 0.5f, centre.y - size * 0.5f, size, size }; }
    };

    using Slots = std::array<std::optional<Region>, maxHands>;

    static std::vector<Vec2> makeAnchors();
    static Region regionAround (const std::array<Landmark, numHandLandmarks>& pixels);

    void detect (const Frame& frame, int limit);
    std::vector<Region> decodePalms (float side, Vec2 padding, int limit) const;
    std::optional<TrackedHand> trackHand (const Frame& frame, Region& region);
    void recogniseGesture (const std::array<Landmark, numHandLandmarks>& pixels, float cropRotation,
                           float handedness, TrackedHand& hand);
    void removeDuplicates (std::vector<TrackedHand>& hands);

    OnnxModel palmDetector, landmarkModel, gestureEmbedder, gestureClassifier;
    const std::vector<Vec2> anchors;

    std::atomic<int> numHands { 2 };
    Slots slots;  // where each tracked hand is expected in the next frame
    int framesSinceDetection = 0;
    int frameWidth = 0, frameHeight = 0;
};

}  // namespace wpo
