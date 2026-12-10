cmake_minimum_required(VERSION 3.22)
project(ShamanFX VERSION 1.2.1)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_definitions(_USE_MATH_DEFINES)
endif()

add_executable(test_fx tests/test_fx.cpp)
enable_testing()
add_test(NAME fx COMMAND test_fx)

option(SHAMAN_BUILD_PLUGIN "Build the JUCE plugin" ON)
if(SHAMAN_BUILD_PLUGIN)
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
  # Identity codes are PERMANENT: changing them breaks every saved Ableton set.
  juce_add_plugin(ShamanFX
    COMPANY_NAME "SHAMAN APE"
    PRODUCT_NAME "SHAMAN FX"
    PLUGIN_MANUFACTURER_CODE Shap
    PLUGIN_CODE SAfx
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth)
  juce_add_binary_data(ShamanFXData SOURCES resources/emblem.png
    resources/fonts/ArchivoBlack-Regular.ttf resources/fonts/Inter-Bold.otf resources/fonts/DejaVuSansMono.ttf)
  target_sources(ShamanFX PRIVATE source/PluginProcessor.cpp source/PluginEditor.cpp source/NativeDrag.cpp)
  target_include_directories(ShamanFX PRIVATE core source)
  target_compile_definitions(ShamanFX PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
  target_link_libraries(ShamanFX PRIVATE ShamanFXData juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
endif()
