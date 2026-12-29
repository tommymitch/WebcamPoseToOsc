juce_add_console_app(wpo_tests PRODUCT_NAME "wpo_tests")
target_sources(wpo_tests PRIVATE Tests.cpp)
target_compile_definitions(wpo_tests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(wpo_tests PRIVATE
    wpo_camera
    wpo_osc
    wpo_models
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

add_test(NAME wpo_tests COMMAND wpo_tests)
