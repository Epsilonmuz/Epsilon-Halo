# Epsilon Halo - CMake build (CI and alternative to the Projucer project).
#   cmake -B build -DEPSILON_HALO_BUILD_TESTS=ON && cmake --build build --config Release
# Expects JUCE 9.0.5 in ./JUCE (bundled in the Projucer ZIP, fetched by CI).
cmake_minimum_required(VERSION 3.22)
project(EpsilonHalo VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")
add_subdirectory(JUCE EXCLUDE_FROM_ALL)

set(EPSILON_HALO_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND EPSILON_HALO_FORMATS AU)
endif()

juce_add_plugin(EpsilonHalo
    VERSION 1.0.0
    COMPANY_NAME "Epsilon Sounds"
    COMPANY_WEBSITE "https://github.com/Epsilonmuz"
    BUNDLE_ID com.epsilonsounds.halo
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Epsi
    PLUGIN_CODE Ehlo
    FORMATS ${EPSILON_HALO_FORMATS}
    VST3_CATEGORIES Fx Reverb
    AU_MAIN_TYPE kAudioUnitType_Effect
    PRODUCT_NAME "Epsilon Halo"
    DESCRIPTION "Studio reverb")
juce_generate_juce_header(EpsilonHalo)

target_sources(EpsilonHalo PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(EpsilonHalo PRIVATE Source)
target_compile_features(EpsilonHalo PRIVATE cxx_std_17)
target_compile_definitions(EpsilonHalo PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(EpsilonHalo
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

option(EPSILON_HALO_BUILD_TESTS "Build the engine and processor tests" OFF)
if(EPSILON_HALO_BUILD_TESTS)
    enable_testing()
    add_executable(EpsilonHaloEngineTests Tests/EngineTests.cpp)
    target_include_directories(EpsilonHaloEngineTests PRIVATE Source)
    target_compile_features(EpsilonHaloEngineTests PRIVATE cxx_std_17)
    add_test(NAME EpsilonHaloEngine COMMAND EpsilonHaloEngineTests)

    add_executable(EpsilonHaloProcessorTests Tests/ProcessorTests.cpp)
    target_compile_features(EpsilonHaloProcessorTests PRIVATE cxx_std_17)
    target_include_directories(EpsilonHaloProcessorTests PRIVATE Source JUCE/modules
        "${CMAKE_CURRENT_BINARY_DIR}/EpsilonHalo_artefacts/JuceLibraryCode")
    target_link_libraries(EpsilonHaloProcessorTests PRIVATE EpsilonHalo)
    add_test(NAME EpsilonHaloProcessor COMMAND EpsilonHaloProcessorTests editor-snapshot.png)
endif()
