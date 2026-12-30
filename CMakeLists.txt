cmake_minimum_required(VERSION 3.22)
project(ModeTrackEasyFX VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(ModeTrackFX PRODUCT_NAME "ModeTrack Easy FX" COMPANY_NAME "ModeTrack"
  PLUGIN_MANUFACTURER_CODE Mdtk PLUGIN_CODE Mefx FORMATS VST3 AU Standalone
  VST3_CATEGORIES Fx)
juce_generate_juce_header(ModeTrackFX)
target_sources(ModeTrackFX PRIVATE Source/Processor.cpp)
target_compile_definitions(ModeTrackFX PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ModeTrackFX PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
