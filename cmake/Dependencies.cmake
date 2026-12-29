# Everything the project needs, pinned by version and SHA256:
#   JUCE          (AGPLv3 or commercial JUCE licence)
#   ONNX Runtime  (MIT), as a prebuilt static library -> target wpo::onnxruntime
#   the models    (Apache 2.0), into WPO_MODELS_DIR
include(FetchContent)

# --- JUCE -------------------------------------------------------------------
FetchContent_Declare(JUCE
    URL "https://github.com/juce-framework/JUCE/archive/refs/tags/9.0.5.tar.gz"
    URL_HASH "SHA256=d92207f51ba728d3d195b6d5e93ecd049717a915fc250ff6844c32ea7272315a"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(JUCE)

# --- ONNX Runtime -----------------------------------------------------------
# Microsoft only publishes shared libraries. These are static builds of the same
# source from the anira project, so the app stays a single self-contained file.
set(WPO_ONNXRUNTIME_ROOT "" CACHE PATH "Use this static ONNX Runtime (include/ and lib/) instead of downloading one")

if(WPO_ONNXRUNTIME_ROOT)
    set(_ort_root "${WPO_ONNXRUNTIME_ROOT}")
else()
    if(APPLE)
        set(_ort_arch "${CMAKE_SYSTEM_PROCESSOR}")
        if(CMAKE_OSX_ARCHITECTURES)
            set(_ort_arch "${CMAKE_OSX_ARCHITECTURES}")
        endif()
        if(_ort_arch STREQUAL "arm64")
            set(_ort_package "macOS-arm64-static")
            set(_ort_sha "3329d8a85ec54b61a898f84f3c3e6da180868f9dbbba4b6362692ad5df9e4998")
        elseif(_ort_arch STREQUAL "x86_64")
            set(_ort_package "macOS-x86_64-static")
            set(_ort_sha "20dfa6796d5f43a6723b7f1e26286429377785babc729bdfb64d7cac55d16f33")
        else()
            message(FATAL_ERROR "Build one architecture at a time (arm64 or x86_64), not '${_ort_arch}'")
        endif()
    elseif(WIN32)
        # The MSVC debug runtime needs a library built against it.
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(_ort_package "Windows-x86_64-static-debug")
            set(_ort_sha "0971d1c3f57edbe2bfe0cc86f70ab2160e59cf01d0176ef79c3f746cc54c8dff")
        else()
            set(_ort_package "Windows-x86_64-static")
            set(_ort_sha "9abd843c91eb0309d8e21c29a9d775e11025368772b0a32e25d378391fbf9749")
        endif()
    endif()
    FetchContent_Declare(wpo_onnxruntime
        URL "https://github.com/anira-project/backends/releases/download/v2.4.0/onnxruntime-1.26.0-${_ort_package}.zip"
        URL_HASH "SHA256=${_ort_sha}"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SOURCE_SUBDIR no-cmake-project)
    FetchContent_MakeAvailable(wpo_onnxruntime)
    set(_ort_root "${wpo_onnxruntime_SOURCE_DIR}")
endif()

add_library(wpo_onnxruntime STATIC IMPORTED GLOBAL)
add_library(wpo::onnxruntime ALIAS wpo_onnxruntime)
set_target_properties(wpo_onnxruntime PROPERTIES
    IMPORTED_LOCATION "${_ort_root}/lib/${CMAKE_STATIC_LIBRARY_PREFIX}onnxruntime${CMAKE_STATIC_LIBRARY_SUFFIX}"
    INTERFACE_INCLUDE_DIRECTORIES "${_ort_root}/include")
if(APPLE)
    target_link_libraries(wpo_onnxruntime INTERFACE "-framework Foundation" "-framework CoreML")
endif()

# --- Models -----------------------------------------------------------------
set(WPO_MODELS_DIR "${CMAKE_BINARY_DIR}/models" CACHE PATH "Where the ONNX models are kept")

function(wpo_fetch_model name sha256)
    set(file "${WPO_MODELS_DIR}/${name}")
    if(EXISTS "${file}")
        file(SHA256 "${file}" actual)
        if(actual STREQUAL sha256)
            return()
        endif()
    endif()
    foreach(url IN ITEMS
            "https://huggingface.co/anira-project/realtime-inference-workshop/resolve/main/handtracking/${name}"
            "https://github.com/anira-project/realtime-inference-workshop/releases/download/workshop-model/${name}")
        message(STATUS "Downloading ${name}")
        file(DOWNLOAD "${url}" "${file}.part" TLS_VERIFY ON)
        file(SHA256 "${file}.part" actual)
        if(actual STREQUAL sha256)
            file(RENAME "${file}.part" "${file}")
            return()
        endif()
        file(REMOVE "${file}.part")
    endforeach()
    message(FATAL_ERROR "Could not download ${name}, or it does not match its SHA256")
endfunction()

wpo_fetch_model(hand_detector.onnx             431501d81309306a0526d333df5ff23eccb4e01987bc20d19c56e47a001f2873)
wpo_fetch_model(hand_landmarks_detector.onnx   b4ac6e8ad824556264bd2e76141881904beeab80b63c9de56449dedbadf23471)
wpo_fetch_model(gesture_embedder.onnx          b58c43055433d21c4075a0a5bdb9d641f418960dbbbf0a8673558a8b2ed6991e)
wpo_fetch_model(canned_gesture_classifier.onnx 0878082b485c565b9d95ccd805bf2d83e9a7cebe198d7899f26094d626433cd4)
