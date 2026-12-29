cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest supported macOS")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Apple Silicon and Intel")

project(TransitionFX VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.7
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# The two codes identify the plugin to Live. Changing them breaks saved sets.
juce_add_plugin(TransitionFX
    COMPANY_NAME "Transition FX"
    BUNDLE_ID com.transitionfx.plugin
    PLUGIN_MANUFACTURER_CODE Tfxp
    PLUGIN_CODE Tfx1
    FORMATS VST3
    VST3_CATEGORIES Fx Filter Reverb
    PRODUCT_NAME "Transition FX"
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)

target_sources(TransitionFX PRIVATE src/Plugin.cpp)

target_compile_definitions(TransitionFX PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(TransitionFX
    PRIVATE juce::juce_audio_processors
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
