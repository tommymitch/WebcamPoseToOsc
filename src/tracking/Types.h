#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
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
    for a hand, the hips for a body); negative is closer to the camera. */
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

inline constexpr int numBodyLandmarks = 33;

struct TrackedBody
{
    float confidence = 0.0f;
    std::array<Landmark, numBodyLandmarks> landmarks;
    std::array<float, numBodyLandmarks> visibility;  // 0..1, low if hidden or out of view
};

inline constexpr int numFaceLandmarks = 478;
inline constexpr int numExpressions = 52;

/** Left and right are the person's own. */
inline constexpr std::array<std::string_view, numExpressions> expressionNames {
    "_neutral", "browDownLeft", "browDownRight", "browInnerUp",
    "browOuterUpLeft", "browOuterUpRight", "cheekPuff", "cheekSquintLeft",
    "cheekSquintRight", "eyeBlinkLeft", "eyeBlinkRight", "eyeLookDownLeft",
    "eyeLookDownRight", "eyeLookInLeft", "eyeLookInRight", "eyeLookOutLeft",
    "eyeLookOutRight", "eyeLookUpLeft", "eyeLookUpRight", "eyeSquintLeft",
    "eyeSquintRight", "eyeWideLeft", "eyeWideRight", "jawForward",
    "jawLeft", "jawOpen", "jawRight", "mouthClose",
    "mouthDimpleLeft", "mouthDimpleRight", "mouthFrownLeft", "mouthFrownRight",
    "mouthFunnel", "mouthLeft", "mouthLowerDownLeft", "mouthLowerDownRight",
    "mouthPressLeft", "mouthPressRight", "mouthPucker", "mouthRight",
    "mouthRollLower", "mouthRollUpper", "mouthShrugLower", "mouthShrugUpper",
    "mouthSmileLeft", "mouthSmileRight", "mouthStretchLeft", "mouthStretchRight",
    "mouthUpperUpLeft", "mouthUpperUpRight", "noseSneerLeft", "noseSneerRight"
};

struct TrackedFace
{
    float confidence = 0.0f;
    std::array<Landmark, numFaceLandmarks> landmarks;
    std::array<float, numExpressions> expressions;  // 0..1, in the order of expressionNames
};

enum class TrackingKind
{
    hands,
    body,
    face
};

/** What one tracker found in one frame. Only the member for its kind is used. */
struct TrackingResult
{
    TrackingKind kind = TrackingKind::hands;
    std::vector<TrackedHand> hands;
    std::optional<TrackedBody> body;
    std::optional<TrackedFace> face;
    double processingMs = 0.0;
};

}  // namespace wpo
