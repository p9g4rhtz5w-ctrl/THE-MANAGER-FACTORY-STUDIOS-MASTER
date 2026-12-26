cmake_minimum_required(VERSION 3.22)
project(TMFStudiosMaster VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE local (-DJUCE_DIR=...) o descarga automatica
set(JUCE_DIR "" CACHE PATH "Carpeta de JUCE")
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

juce_add_plugin(TMFMaster
  COMPANY_NAME "The Manager Factory Studios"
  PRODUCT_NAME "THE MANAGER FACTORY STUDIOS MASTER"
  PLUGIN_MANUFACTURER_CODE Tmfs
  PLUGIN_CODE Tmsm
  FORMATS ${FORMATS}
  VST3_CATEGORIES Fx Analyzer
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE)

juce_add_binary_data(TMFAssets SOURCES
  Resources/Fonts/Inter-Regular.otf Resources/Fonts/Inter-SemiBold.otf Resources/Fonts/Inter-Bold.otf)
set_target_properties(TMFAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(TMFMaster PRIVATE
  Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/SpectrumAnalyzer.cpp
  Source/LoudnessMeter.cpp Source/PeakMeter.cpp Source/StereoAnalyzer.cpp
  Source/TonalBalance.cpp Source/PresetManager.cpp Source/CustomLookAndFeel.cpp)

target_compile_definitions(TMFMaster PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(TMFMaster
  PRIVATE TMFAssets juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(TMF_TESTS "Compilar pruebas" OFF)
if(TMF_TESTS)
  add_executable(TMFTests Tests/Tests.cpp)
  target_link_libraries(TMFTests PRIVATE TMFMaster)
  target_compile_definitions(TMFTests PRIVATE $<TARGET_PROPERTY:TMFMaster,COMPILE_DEFINITIONS>)
  target_include_directories(TMFTests PRIVATE $<TARGET_PROPERTY:TMFMaster,INCLUDE_DIRECTORIES> Source)
endif()
