cmake_minimum_required(VERSION 3.22)

project(SimpleSaturatorStepByStep VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (DEFINED JUCE_SOURCE_DIR AND EXISTS "${JUCE_SOURCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_SOURCE_DIR}" JUCE)
else()
    find_package(JUCE CONFIG REQUIRED)
endif()

juce_add_plugin(SimpleSaturatorStepByStep
    COMPANY_NAME "daudio"
    BUNDLE_ID dev.daudio.simplesaturatorstepbystep
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Daud
    PLUGIN_CODE Ss02
    FORMATS VST3 Standalone
    PRODUCT_NAME "SimpleSaturatorStepByStep"
)

target_sources(SimpleSaturatorStepByStep
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
)

target_link_libraries(SimpleSaturatorStepByStep
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

target_compile_definitions(SimpleSaturatorStepByStep
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

juce_generate_juce_header(SimpleSaturatorStepByStep)

