cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment target")

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

project(KronosonSolis VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/JUCE/CMakeLists.txt")
    add_subdirectory(external/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(SOLIS_FORMATS VST3 AU Standalone)
else()
    set(SOLIS_FORMATS VST3 Standalone)
endif()

set(SOLIS_PLUGIN_SOURCES
    Source/Parameters/ParameterLayout.cpp
    Source/Presets/PresetManager.cpp
    Source/DSP/Transformers/BV511Transformer.cpp
    Source/DSP/Transformers/BV512Transformer.cpp
    Source/DSP/Tubes/V76TubeStage.cpp
    Source/DSP/Tubes/V76Amplifier.cpp
    Source/DSP/Filters/V76InputFilters.cpp
    Source/DSP/Filters/V76PassiveEQ.cpp
    Source/DSP/Engine/SolisDSPChain.cpp
    Source/UI/SolisLookAndFeel.cpp
    Source/UI/VUMeterComponent.cpp
    Source/UI/SettingsOverlay.cpp
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
)

juce_add_plugin(KronosonSolis
    COMPANY_NAME "Kronoson"
    BUNDLE_ID "com.kronoson.solis"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Kron
    PLUGIN_CODE Sols
    FORMATS ${SOLIS_FORMATS}
    PRODUCT_NAME "Solis"
    VST3_CATEGORIES Fx Distortion Filter
)

target_sources(KronosonSolis
    PRIVATE
        ${SOLIS_PLUGIN_SOURCES}
)

target_include_directories(KronosonSolis
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

target_compile_definitions(KronosonSolis
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(KronosonSolis
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

option(SOLIS_BUILD_TESTS "Build standalone C++20 DSP unit tests" ON)
if(SOLIS_BUILD_TESTS)
    enable_testing()

    add_executable(PentodeCurveTests
        Tests/PentodeCurveTests.cpp
    )
    target_include_directories(PentodeCurveTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")

    add_executable(PassiveFilterTests
        Tests/PassiveFilterTests.cpp
        Source/DSP/Filters/V76InputFilters.cpp
        Source/DSP/Filters/V76PassiveEQ.cpp
    )
    target_include_directories(PassiveFilterTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")

    add_executable(TransformerTests
        Tests/TransformerTests.cpp
        Source/DSP/Transformers/BV511Transformer.cpp
        Source/DSP/Transformers/BV512Transformer.cpp
    )
    target_include_directories(TransformerTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")

    add_executable(TubeAmplifierTests
        Tests/TubeAmplifierTests.cpp
        Source/DSP/Tubes/V76TubeStage.cpp
        Source/DSP/Tubes/V76Amplifier.cpp
        Source/DSP/Filters/V76PassiveEQ.cpp
    )
    target_include_directories(TubeAmplifierTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")

    add_executable(SolisDSPChainTests
        Tests/SolisDSPChainTests.cpp
        Source/DSP/Transformers/BV511Transformer.cpp
        Source/DSP/Transformers/BV512Transformer.cpp
        Source/DSP/Tubes/V76TubeStage.cpp
        Source/DSP/Tubes/V76Amplifier.cpp
        Source/DSP/Filters/V76InputFilters.cpp
        Source/DSP/Filters/V76PassiveEQ.cpp
        Source/DSP/Engine/SolisDSPChain.cpp
    )
    target_include_directories(SolisDSPChainTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
    target_compile_definitions(SolisDSPChainTests
        PRIVATE
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
    )
    target_link_libraries(SolisDSPChainTests
        PRIVATE
            juce::juce_dsp
            juce::juce_audio_basics
    )

    add_executable(PluginProcessorTests
        Tests/PluginProcessorTests.cpp
        ${SOLIS_PLUGIN_SOURCES}
    )
    target_include_directories(PluginProcessorTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
    target_compile_definitions(PluginProcessorTests
        PRIVATE
            JucePlugin_Name="Solis"
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
    )
    target_link_libraries(PluginProcessorTests
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
    )

    if(MSVC)
        target_compile_options(PentodeCurveTests    PRIVATE /W4)
        target_compile_options(PassiveFilterTests   PRIVATE /W4)
        target_compile_options(TransformerTests     PRIVATE /W4)
        target_compile_options(TubeAmplifierTests   PRIVATE /W4)
        target_compile_options(SolisDSPChainTests   PRIVATE /W4)
        target_compile_options(PluginProcessorTests PRIVATE /W4)
    else()
        target_compile_options(PentodeCurveTests    PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(PassiveFilterTests   PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(TransformerTests     PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(TubeAmplifierTests   PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(SolisDSPChainTests   PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(PluginProcessorTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME PentodeCurveTests    COMMAND PentodeCurveTests)
    add_test(NAME PassiveFilterTests   COMMAND PassiveFilterTests)
    add_test(NAME TransformerTests     COMMAND TransformerTests)
    add_test(NAME TubeAmplifierTests   COMMAND TubeAmplifierTests)
    add_test(NAME SolisDSPChainTests   COMMAND SolisDSPChainTests)
    add_test(NAME PluginProcessorTests COMMAND PluginProcessorTests)
endif()
