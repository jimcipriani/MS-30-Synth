cmake_minimum_required(VERSION 3.22)
project(MS30 VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# Use a local copy of JUCE if given with -DJUCE_DIR=..., otherwise download it
if(DEFINED JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.15 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(MS30_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND MS30_FORMATS AU)
endif()

juce_add_plugin(MS30
  PRODUCT_NAME "MS-30 Synth"
  COMPANY_NAME "MS-30 Synth project"
  BUNDLE_ID org.ms30project.ms30
  PLUGIN_MANUFACTURER_CODE Ms3p
  PLUGIN_CODE Ms30
  FORMATS ${MS30_FORMATS}
  ICON_BIG ${CMAKE_CURRENT_SOURCE_DIR}/assets/icon-1024.png
  ICON_SMALL ${CMAKE_CURRENT_SOURCE_DIR}/assets/icon-64.png
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  VST3_CATEGORIES Instrument Synth
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD FALSE)

# JUCE makes a Mac icon with only two sizes; use the complete one instead
set(MS30_MAC_ICON "${CMAKE_CURRENT_BINARY_DIR}/MS30_artefacts/JuceLibraryCode/AppIcon.icns")
if(EXISTS "${MS30_MAC_ICON}")
  configure_file(assets/AppIcon.icns "${MS30_MAC_ICON}" COPYONLY)
endif()

juce_add_binary_data(MS30Assets SOURCES assets/face.jpg assets/BarlowSemiCondensed-Medium.ttf)

target_sources(MS30 PRIVATE src/PluginProcessor.cpp src/PluginEditor.cpp)
target_compile_definitions(MS30 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(MS30 PRIVATE MS30Assets juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
