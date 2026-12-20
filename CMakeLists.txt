cmake_minimum_required(VERSION 3.22)
project(ReverseStutter VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ReverseStutter
    COMPANY_NAME "RaW Audios"
    PLUGIN_MANUFACTURER_CODE RawA
    PLUGIN_CODE RvSt
    FORMATS VST3
    PRODUCT_NAME "Reverse and Stutter"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

file(GLOB_RECURSE SRC CONFIGURE_DEPENDS Source/*.cpp Source/*.h)
target_sources(ReverseStutter PRIVATE ${SRC})
target_include_directories(ReverseStutter PRIVATE Source)

target_compile_definitions(ReverseStutter PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(ReverseStutter
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
