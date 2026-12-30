juce_add_gui_app(WebcamPoseToOsc
    PRODUCT_NAME "WebcamPoseToOsc"
    BUNDLE_ID "io.github.tommymitch.WebcamPoseToOsc"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/images/icon.png"
    CAMERA_PERMISSION_ENABLED TRUE
    CAMERA_PERMISSION_TEXT "The camera is used to track your movement. Video never leaves this computer.")

juce_add_binary_data(wpo_app_assets NAMESPACE AppAssets HEADER_NAME "AppAssets.h" SOURCES
    images/mica-lab.svg
    fonts/Questrial-Regular.ttf)

target_sources(WebcamPoseToOsc PRIVATE
    Main.cpp
    MainComponent.cpp
    CameraView.cpp
    OscPanel.cpp
    Style.cpp)

target_compile_definitions(WebcamPoseToOsc PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:WebcamPoseToOsc,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:WebcamPoseToOsc,JUCE_VERSION>")

target_link_libraries(WebcamPoseToOsc PRIVATE
    wpo_app_assets
    wpo_camera
    wpo_osc
    wpo_models
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
