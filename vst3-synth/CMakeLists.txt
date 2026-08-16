cmake_minimum_required(VERSION 3.22)

project(NovaWaveSynth VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(NovaWaveSynth
    COMPANY_NAME "NovaWave"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Nwav
    PLUGIN_CODE Nwv1
    FORMATS VST3 Standalone
    PRODUCT_NAME "NovaWave"
)

juce_generate_juce_header(NovaWaveSynth)

target_sources(NovaWaveSynth
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Params.cpp
        Source/PresetManager.cpp
        Source/DSP/Wavetables.cpp
        Source/DSP/ModMatrix.cpp
        Source/DSP/SynthVoice.cpp
        Source/GUI/WavetableDisplay.cpp
        Source/GUI/NovaLookAndFeel.cpp
)

target_compile_definitions(NovaWaveSynth
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(NovaWaveSynth
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
