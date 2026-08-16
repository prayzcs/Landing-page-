cmake_minimum_required(VERSION 3.22)

project(DrumFillGenerator VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS architectures")
endif()

option(DFG_BUILD_PLUGIN "Build the VST3 / AU plugin targets (requires JUCE)" ON)
option(DFG_BUILD_TESTS  "Build the headless core test runner"                ON)
option(DFG_BUILD_STANDALONE "Also build the standalone application"          ON)

set(DFG_JUCE_PATH "" CACHE PATH "Path to a local JUCE checkout (leave empty to download it)")
set(DFG_JUCE_TAG  "8.0.4" CACHE STRING "JUCE tag to fetch when DFG_JUCE_PATH is empty")

#-------------------------------------------------------------------------------
# The engine: pure C++17, no JUCE. Everything musical lives here, which is what
# lets the test runner exercise it without an audio device or a GUI.
#-------------------------------------------------------------------------------
add_library(dfg_core STATIC
    Source/Core/DrumSynth.cpp
    Source/Core/FillGenerator.cpp
    Source/Core/FillLibrary.cpp
    Source/Core/FillPattern.cpp
    Source/Core/FillTemplates.cpp
    Source/Core/Json.cpp
    Source/Core/PatternAnalyzer.cpp)

target_include_directories(dfg_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Source/Core)
set_target_properties(dfg_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    target_compile_options(dfg_core PRIVATE /W4)
else()
    target_compile_options(dfg_core PRIVATE -Wall -Wextra)
endif()

#-------------------------------------------------------------------------------
# Tests
#-------------------------------------------------------------------------------
if(DFG_BUILD_TESTS)
    enable_testing()
    add_executable(DrumFillGeneratorTests Tests/CoreTests.cpp)
    target_link_libraries(DrumFillGeneratorTests PRIVATE dfg_core)
    add_test(NAME core COMMAND DrumFillGeneratorTests)
endif()

#-------------------------------------------------------------------------------
# Plugin
#-------------------------------------------------------------------------------
if(DFG_BUILD_PLUGIN)
    if(DFG_JUCE_PATH)
        message(STATUS "Drum Fill Generator: using JUCE from ${DFG_JUCE_PATH}")
        add_subdirectory(${DFG_JUCE_PATH} ${CMAKE_BINARY_DIR}/JUCE EXCLUDE_FROM_ALL)
    else()
        message(STATUS "Drum Fill Generator: fetching JUCE ${DFG_JUCE_TAG}")
        include(FetchContent)
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG        ${DFG_JUCE_TAG}
            GIT_SHALLOW    TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()

    set(DFG_FORMATS VST3)

    if(APPLE)
        list(APPEND DFG_FORMATS AU)
    endif()

    if(DFG_BUILD_STANDALONE)
        list(APPEND DFG_FORMATS Standalone)
    endif()

    juce_add_plugin(DrumFillGenerator
        COMPANY_NAME                "Fill Lab"
        BUNDLE_ID                   "com.filllab.drumfillgenerator"
        PLUGIN_MANUFACTURER_CODE    Fllb
        PLUGIN_CODE                 Dfg1
        FORMATS                     ${DFG_FORMATS}
        PRODUCT_NAME                "Drum Fill Generator"
        DESCRIPTION                 "Template driven drum fill generator"
        IS_SYNTH                    TRUE
        NEEDS_MIDI_INPUT            TRUE
        NEEDS_MIDI_OUTPUT           TRUE
        IS_MIDI_EFFECT              FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        COPY_PLUGIN_AFTER_BUILD     FALSE
        VST3_CATEGORIES             "Instrument" "Drum")

    target_sources(DrumFillGenerator PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/GUI/FillLookAndFeel.cpp
        Source/GUI/TemplateSelector.cpp
        Source/GUI/ParameterPanel.cpp
        Source/GUI/StepSequencerComponent.cpp
        Source/GUI/PresetBrowser.cpp
        Source/GUI/PerformancePads.cpp
        Source/GUI/TransportBar.cpp)

    target_compile_definitions(DrumFillGenerator PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0)

    target_link_libraries(DrumFillGenerator
        PRIVATE
            dfg_core
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()
