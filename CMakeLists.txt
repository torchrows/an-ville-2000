cmake_minimum_required(VERSION 3.22)
project(AnVille2000 VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Universal binary on Mac (Apple Silicon + Intel). Must be set before JUCE is pulled in.
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "" FORCE)
  if(NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
  endif()
endif()
if(MSVC)
  # static runtime: no "missing VCRUNTIME140.dll" on other PCs
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(FetchContent)
# JUCE is downloaded automatically the first time you configure (needs internet once).
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.15 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

set(ANVILLE_FORMATS VST3)
set(ANVILLE_COPY FALSE)
if(APPLE)
  set(ANVILLE_COPY TRUE)
endif()
if(APPLE)
  list(APPEND ANVILLE_FORMATS AU)
endif()

juce_add_plugin(AnVille2000
  COMPANY_NAME "AnVille"
  BUNDLE_ID "com.anville.anville2000"
  PLUGIN_MANUFACTURER_CODE Anvl
  PLUGIN_CODE Av2k
  PRODUCT_NAME "AnVille 2000"
  PLUGIN_NAME "An(Ville) 2000"
  DESCRIPTION "MIDI bank, generator, vocal FX and automation moves"
  FORMATS ${ANVILLE_FORMATS}
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  VST3_CATEGORIES Fx
  AU_MAIN_TYPE kAudioUnitType_Effect
  COPY_PLUGIN_AFTER_BUILD ${ANVILLE_COPY})

target_sources(AnVille2000 PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp
  Source/core/Styles.cpp
  Source/core/MidiGen.cpp
  Source/core/Engine.cpp)

target_compile_definitions(AnVille2000 PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(AnVille2000
  PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_gui_extra
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Offline tool that writes the MIDI pack (not needed for the plugin)
add_executable(anville_bankexport tools/bankexport.cpp Source/core/Styles.cpp Source/core/MidiGen.cpp)
