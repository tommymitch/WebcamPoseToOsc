cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "13.4" CACHE STRING "Oldest macOS to support")

project(WebcamPoseToOsc VERSION 0.1.0 LANGUAGES C CXX)

if(APPLE)
    enable_language(OBJC OBJCXX)
elseif(NOT WIN32)
    message(FATAL_ERROR "WebcamPoseToOsc supports macOS and Windows")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(WPO_BUILD_APP "Build the standalone app" ${PROJECT_IS_TOP_LEVEL})
option(WPO_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})

include(cmake/Dependencies.cmake)

# Tracking: plain C++ and ONNX Runtime, no JUCE.
add_library(wpo_tracking STATIC
    src/tracking/BodyTracker.cpp
    src/tracking/FaceTracker.cpp
    src/tracking/HandTracker.cpp
    src/tracking/LandmarkSmoother.cpp
    src/tracking/OnnxModel.cpp
    src/tracking/RegionDetector.cpp
    src/tracking/TrackingWorker.cpp)
target_include_directories(wpo_tracking PUBLIC src)
target_link_libraries(wpo_tracking PUBLIC wpo::onnxruntime)
target_compile_features(wpo_tracking PUBLIC cxx_std_20)

juce_add_binary_data(wpo_models
    HEADER_NAME WpoModels.h
    NAMESPACE WpoModels
    SOURCES
        "${WPO_MODELS_DIR}/hand_detector.onnx"
        "${WPO_MODELS_DIR}/hand_landmarks_detector.onnx"
        "${WPO_MODELS_DIR}/gesture_embedder.onnx"
        "${WPO_MODELS_DIR}/canned_gesture_classifier.onnx"
        "${WPO_MODELS_DIR}/pose_detector.onnx"
        "${WPO_MODELS_DIR}/pose_landmarks_detector.onnx"
        "${WPO_MODELS_DIR}/face_detector.onnx"
        "${WPO_MODELS_DIR}/face_landmarks_detector.onnx"
        "${WPO_MODELS_DIR}/face_blendshapes.onnx")

target_include_directories(wpo_models INTERFACE src)
target_link_libraries(wpo_models INTERFACE wpo_tracking)

# Camera and OSC use JUCE modules, which are compiled into the final target, so
# these are interface libraries: link them from any JUCE app.
set(_wpo_src "${CMAKE_CURRENT_SOURCE_DIR}/src")

add_library(wpo_osc INTERFACE)
target_sources(wpo_osc INTERFACE "${_wpo_src}/osc/OscItems.cpp" "${_wpo_src}/osc/OscOutput.cpp")
target_link_libraries(wpo_osc INTERFACE wpo_tracking juce::juce_osc)

add_library(wpo_camera INTERFACE)
target_link_libraries(wpo_camera INTERFACE wpo_tracking juce::juce_graphics juce::juce_events)
if(APPLE)
    target_sources(wpo_camera INTERFACE "${_wpo_src}/camera/CameraInput_mac.mm")
    target_link_libraries(wpo_camera INTERFACE
        "-framework AVFoundation" "-framework CoreMedia" "-framework CoreVideo")
else()
    target_sources(wpo_camera INTERFACE "${_wpo_src}/camera/CameraInput_windows.cpp")
    target_compile_definitions(wpo_camera INTERFACE JUCE_USE_CAMERA=1)
    target_link_libraries(wpo_camera INTERFACE juce::juce_video)
endif()

if(WPO_BUILD_APP)
    add_subdirectory(app)
endif()

if(WPO_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
