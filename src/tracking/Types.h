#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace wpo
{

struct Vec2
{
    float x = 0.0f;
    float y = 0.0f;
};

/** x and y are 0..1 across the (unmirrored) camera image, y pointing down.
    z is depth in the same scale as x, relative to a reference point (the wrist
    for a hand); negative is closer to the camera. */
struct Landmark
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

/** A BGRA image. Copies share the pixels, which stay valid while `owner` does. */
struct Frame
{
    const std::uint8_t* pixels = nullptr;
    int width = 0;
    int height = 0;
    int stride = 0;            // bytes per row
    double timeSeconds = 0.0;  // when it was captured, on a monotonic clock
    std::shared_ptr<const void> owner;

    bool isValid() const { return pixels != nullptr && width > 0 && height > 0; }
};

inline constexpr int numHandLandmarks = 21;

struct TrackedHand
{
    int id = 0;  // stable for as long as the hand is tracked
    bool isRight = false;
    float confidence = 0.0f;
    std::string gesture;  // empty if none is recognised
    float gestureScore = 0.0f;
    std::array<Landmark, numHandLandmarks> landmarks;
};

/** What a tracker found in one frame. Body and face results will join the hands here. */
struct TrackingResult
{
    std::vector<TrackedHand> hands;
    double processingMs = 0.0;
};

}  // namespace wpo
