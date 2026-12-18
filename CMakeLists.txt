cmake_minimum_required(VERSION 3.22)
project(ShamanFX VERSION 2.16.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_definitions(_USE_MATH_DEFINES)
endif()

add_executable(test_fx tests/test_fx.cpp)
add_executable(test_shape tests/test_shape.cpp)
add_executable(test_voice tests/test_voice.cpp)
enable_testing()
add_test(NAME fx COMMAND test_fx)
add_test(NAME shape COMMAND test_shape)
add_test(NAME voice COMMAND test_voice)

option(SHAMAN_BUILD_PLUGIN "Build the JUCE plugin" ON)
if(SHAMAN_BUILD_PLUGIN)
  include(FetchContent)
  if(DEFINED JUCE_LOCAL_DIR)
    FetchContent_Declare(JUCE SOURCE_DIR ${JUCE_LOCAL_DIR})
  else()
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  endif()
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
    resources/fonts/ArchivoBlack-Regular.ttf resources/fonts/Inter-Bold.otf resources/fonts/DejaVuSansMono.ttf
    resources/samples/ambience.s16 resources/samples/boing.s16 resources/samples/buried.s16 resources/samples/creepy.s16 resources/samples/dark_impact.s16 resources/samples/door_knock.s16 resources/samples/footsteps.s16 resources/samples/goofy_laugh.s16 resources/samples/helicopter.s16 resources/samples/insect.s16 resources/samples/loon.s16 resources/samples/loons.s16 resources/samples/monkey_laugh.s16 resources/samples/monkeys.s16 resources/samples/motorcycle.s16 resources/samples/okiku.s16 resources/samples/page.s16 resources/samples/paranormal.s16 resources/samples/raven.s16 resources/samples/sheath.s16 resources/samples/slow_swoosh.s16 resources/samples/swoosh_boom.s16 resources/samples/wolf_howl.s16 resources/samples/wolves.s16 resources/samples/wood_crack.s16)
  target_sources(ShamanFX PRIVATE source/PluginProcessor.cpp source/PluginEditor.cpp source/NativeDrag.cpp)
  target_include_directories(ShamanFX PRIVATE core source)
  target_compile_definitions(ShamanFX PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
  target_link_libraries(ShamanFX PRIVATE ShamanFXData juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

  # UI snapshot tool: renders the plugin window to PNG on CI, so the look can be checked without a DAW.
  juce_add_console_app(ShamanFXSnapshot PRODUCT_NAME "SHAMAN FX Snapshot")
  target_sources(ShamanFXSnapshot PRIVATE tools/snapshot.cpp source/PluginProcessor.cpp source/PluginEditor.cpp source/NativeDrag.cpp)
  target_include_directories(ShamanFXSnapshot PRIVATE core source)
  target_compile_definitions(ShamanFXSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0
    JucePlugin_VersionString="${PROJECT_VERSION}" JUCE_STANDALONE_APPLICATION=1)
  # pad playback simulator (local check of taps / holds / loop smoothness)
  juce_add_console_app(ShamanFXPadSim PRODUCT_NAME "SHAMAN FX PadSim")
  target_sources(ShamanFXPadSim PRIVATE tools/padsim.cpp source/PluginProcessor.cpp source/PluginEditor.cpp source/NativeDrag.cpp)
  target_include_directories(ShamanFXPadSim PRIVATE core source)
  target_compile_definitions(ShamanFXPadSim PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0
    JucePlugin_VersionString="${PROJECT_VERSION}" JUCE_STANDALONE_APPLICATION=1)
  target_link_libraries(ShamanFXPadSim PRIVATE ShamanFXData juce::juce_audio_utils juce::juce_audio_processors juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags)
  target_link_libraries(ShamanFXSnapshot PRIVATE ShamanFXData juce::juce_audio_utils juce::juce_audio_processors juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
