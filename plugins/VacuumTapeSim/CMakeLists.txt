cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment target" FORCE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
endif()

project(VacuumTapeSim VERSION 1.2.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE)
    set(FORMATS VST3 AU Standalone)
elseif(WIN32)
    set(FORMATS VST3 Standalone)
else()
    set(FORMATS VST3 Standalone)
endif()

# Locate local JUCE or FetchContent JUCE 8.0.4
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../JUCE")
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../JUCE" JUCE)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE")
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/JUCE" JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(VacuumTapeSim
    COMPANY_NAME "Kijjaz"
    VERSION "1.2.0"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE "Agty"
    PLUGIN_CODE "Vtap"
    VST3_AUTO_MANIFEST FALSE
    FORMATS ${FORMATS}
    PRODUCT_NAME "VacuumTapeSim"
    DESCRIPTION "Physical Jiles-Atherton Magnetic Tape & B+ Sag Tube Console"
)

target_sources(VacuumTapeSim
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/DSP/VacuumTapeParams.h
        Source/DSP/VacuumTapePresets.h
        Source/DSP/TapeDSP.h
        Source/UI/AnalysisPanelComponent.h
        Source/UI/CarbonGoldLookAndFeel.h
        Source/UI/CarbonGoldLookAndFeel.cpp
)

target_include_directories(VacuumTapeSim
    PRIVATE
        Source
)

target_compile_definitions(VacuumTapeSim
    PUBLIC
        _USE_MATH_DEFINES
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(VacuumTapeSim
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_basics
        juce::juce_gui_extra
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# --- Automated Loudness Calibration & 96 kHz Sample-Rate Invariance Suite ---
add_executable(calibrate_vacuum_tape_sim
    tools/CalibrateVacuumTapeSim.cpp
)
target_include_directories(calibrate_vacuum_tape_sim PRIVATE Source)
target_compile_definitions(calibrate_vacuum_tape_sim PRIVATE _USE_MATH_DEFINES)
