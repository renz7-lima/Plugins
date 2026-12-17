cmake_minimum_required(VERSION 3.22)
project(SaturadorVST VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(JUCE)

juce_add_binary_data(KronosonAssets SOURCES
    fondo.png
    logo.jpeg
    vu_meter.jpeg
    knob_white.jpeg
    knob_metal.jpeg
    knob_black.jpeg
    switch_up.jpeg
)

juce_add_plugin(SaturadorVST
    COMPANY_NAME "Kronoson"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    PLUGIN_MANUFACTURER_CODE Kron
    PLUGIN_CODE Kv76
    FORMATS VST3
    PRODUCT_NAME "Kronoson V76"
)

target_sources(SaturadorVST PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp
)

target_compile_definitions(SaturadorVST PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(SaturadorVST PRIVATE
    KronosonAssets
    juce::juce_audio_utils
    juce::juce_dsp
PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
