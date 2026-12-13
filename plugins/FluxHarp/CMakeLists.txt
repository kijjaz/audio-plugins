cmake_minimum_required(VERSION 3.22)

project(FluxHarp VERSION 0.6.2 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
    set(PLUGIN_FORMATS VST3 AU Standalone)
else()
    set(PLUGIN_FORMATS VST3 Standalone)
endif()

# --- Dependencies: JUCE 8 ---
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# --- Vintage Walnut & Rusted-Iron Chassis Assets ---
juce_add_binary_data(FluxHarpAssets
    SOURCES
        "Assets/fluxharp_walnut_rust_chassis.jpg"
)

# --- Plugin Definition ---
juce_add_plugin(FluxHarp
    COMPANY_NAME "Kijjaz"
    VERSION "0.6.2"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE "Kijj"
    PLUGIN_CODE "FlHp"
    VST3_AUTO_MANIFEST FALSE
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "FluxHarp"
)

# --- Sources ---
target_sources(FluxHarp
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/UI/FluxHarpLookAndFeel.h
        Source/UI/FluxHarpVisualizer.h
        Source/Audio/FluxHarpPresets.h
        Source/DSP/KeybedProfile88.h
        Source/DSP/KeyActionMechanics.h
        Source/DSP/SharedHarpResonator.h
        Source/DSP/CantileverVoice.h
        Source/DSP/FluxHarpEngine.h
)

# --- Include Directories & Link Libraries ---
target_include_directories(FluxHarp
    PRIVATE
        Source
)

target_link_libraries(FluxHarp
    PRIVATE
        FluxHarpAssets
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_gui_basics
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
)

# --- Compile Definitions ---
target_compile_definitions(FluxHarp
    PUBLIC
        _USE_MATH_DEFINES
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

# --- RPATH ---
set_target_properties(FluxHarp PROPERTIES
    BUILD_WITH_INSTALL_RPATH TRUE
    INSTALL_RPATH "@loader_path"
    JUCE_VST3_MANIFEST_FILE "OFF"
)

# --- Post-Build Signing (Apple Only) ---
if(APPLE)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/sign_plugin.sh")
        add_custom_command(TARGET FluxHarp_VST3 POST_BUILD
            COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/sign_plugin.sh" "$<TARGET_FILE_DIR:FluxHarp_VST3>/../../"
            COMMENT "Signing FluxHarp VST3..."
        )

        if(TARGET FluxHarp_AU)
            add_custom_command(TARGET FluxHarp_AU POST_BUILD
                COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/sign_plugin.sh" "$<TARGET_FILE_DIR:FluxHarp_AU>/../../"
                COMMENT "Signing FluxHarp AU..."
            )
        endif()
    endif()
endif()

# --- Verification & Calibration Tools ---
add_executable(calibrate_fluxharp tools/CalibratePresets.cpp)
target_include_directories(calibrate_fluxharp PRIVATE Source)
target_compile_definitions(calibrate_fluxharp PRIVATE _USE_MATH_DEFINES)

add_executable(test_fluxharp_96k tools/TestSineSweep96k.cpp)
target_include_directories(test_fluxharp_96k PRIVATE Source)
target_compile_definitions(test_fluxharp_96k PRIVATE _USE_MATH_DEFINES)

add_executable(test_fluxharp_zipper tools/TestParamZipper.cpp)
target_include_directories(test_fluxharp_zipper PRIVATE Source)
target_compile_definitions(test_fluxharp_zipper PRIVATE _USE_MATH_DEFINES)

