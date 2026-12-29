#pragma once

#include "tracking/BodyTracker.h"
#include "tracking/FaceTracker.h"
#include "tracking/HandTracker.h"

#include <WpoModels.h>

namespace wpo
{

// Trackers using the models that are compiled in. They throw if a model cannot be loaded.

namespace detail
{
inline std::span<const std::byte> bytes (const char* data, int size)
{
    return std::as_bytes (std::span (data, static_cast<std::size_t> (size)));
}
}  // namespace detail

inline std::unique_ptr<HandTracker> makeHandTracker()
{
    using namespace WpoModels;
    return std::make_unique<HandTracker> (HandTracker::Models {
        .palmDetector = detail::bytes (hand_detector_onnx, hand_detector_onnxSize),
        .landmarks = detail::bytes (hand_landmarks_detector_onnx, hand_landmarks_detector_onnxSize),
        .gestureEmbedder = detail::bytes (gesture_embedder_onnx, gesture_embedder_onnxSize),
        .gestureClassifier = detail::bytes (canned_gesture_classifier_onnx, canned_gesture_classifier_onnxSize) });
}

inline std::unique_ptr<BodyTracker> makeBodyTracker()
{
    using namespace WpoModels;
    return std::make_unique<BodyTracker> (BodyTracker::Models {
        .detector = detail::bytes (pose_detector_onnx, pose_detector_onnxSize),
        .landmarks = detail::bytes (pose_landmarks_detector_onnx, pose_landmarks_detector_onnxSize) });
}

inline std::unique_ptr<FaceTracker> makeFaceTracker()
{
    using namespace WpoModels;
    return std::make_unique<FaceTracker> (FaceTracker::Models {
        .detector = detail::bytes (face_detector_onnx, face_detector_onnxSize),
        .landmarks = detail::bytes (face_landmarks_detector_onnx, face_landmarks_detector_onnxSize),
        .expressions = detail::bytes (face_blendshapes_onnx, face_blendshapes_onnxSize) });
}

}  // namespace wpo
