cmake_minimum_required(VERSION 3.22)
project(Nebula VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(Nebula PRODUCT_NAME "Nebula" COMPANY_NAME "Nebula"
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE FORMATS VST3
  PLUGIN_MANUFACTURER_CODE Nbla PLUGIN_CODE Nb20)
target_sources(Nebula PRIVATE Nebula.cpp)
target_compile_definitions(Nebula PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Nebula PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)
