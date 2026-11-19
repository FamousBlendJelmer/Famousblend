cmake_minimum_required(VERSION 3.22)

project(WagitaSplitter VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(WAGITA_BUILD_TESTS "Bouw ook het testprogramma voor de DSP" OFF)

# Universal binary (Apple Silicon + Intel) zodat de plug-in op elke Mac in Logic Pro draait.
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()

# JUCE: gebruik een lokale kopie via -DJUCE_DIR=/pad/naar/JUCE, anders automatisch downloaden.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(WagitaSplitter
    COMPANY_NAME "Wagita"
    COMPANY_WEBSITE "https://www.wagita.com"
    BUNDLE_ID "com.wagita.splitter"
    PLUGIN_MANUFACTURER_CODE Wgta      # 4 tekens, minstens 1 hoofdletter
    PLUGIN_CODE Wgsp
    PRODUCT_NAME "Wagita Splitter"
    FORMATS AU VST3 Standalone          # AU = het formaat dat Logic Pro gebruikt
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Spatial EQ
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(WagitaSplitterData
    SOURCES
        Resources/fonts/PlayfairDisplay.ttf
        Resources/fonts/OpenSans.ttf)

target_sources(WagitaSplitter PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(WagitaSplitter PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(WagitaSplitter
    PRIVATE
        WagitaSplitterData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(WAGITA_BUILD_TESTS)
    juce_add_console_app(SplitterTests PRODUCT_NAME "SplitterTests")
    target_sources(SplitterTests PRIVATE Tests/SplitterTests.cpp)
    target_compile_definitions(SplitterTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(SplitterTests
        PRIVATE juce::juce_dsp juce::juce_core
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
