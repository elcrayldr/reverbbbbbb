cmake_minimum_required(VERSION 3.22)
project(CrayLdrVocalSpace VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POLICY_DEFAULT_CMP0135 NEW)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(CrayLdrVocalSpace
    COMPANY_NAME "CRAY LDR"
    PLUGIN_MANUFACTURER_CODE Cray
    PLUGIN_CODE Vspc
    FORMATS VST3
    PRODUCT_NAME "CRAY LDR VOCAL SPACE"
    VST3_CATEGORIES Fx Reverb
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(CrayLdrVocalSpace PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/Hardware.h
    Source/Parameters.h
    Source/ReverbCore.h)

target_compile_definitions(CrayLdrVocalSpace PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_compile_options(CrayLdrVocalSpace PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

target_link_libraries(CrayLdrVocalSpace
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)


include(CTest)
if (BUILD_TESTING)
    add_executable(VocalSpaceCoreSmoke tests/ReverbCoreSmoke.cpp)
    target_compile_features(VocalSpaceCoreSmoke PRIVATE cxx_std_17)
    if (MSVC)
        target_compile_options(VocalSpaceCoreSmoke PRIVATE /utf-8)
    endif()
    add_test(NAME VocalSpaceCoreSmoke COMMAND VocalSpaceCoreSmoke)
endif()
