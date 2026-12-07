cmake_minimum_required(VERSION 3.22)

project(Broca VERSION 0.1.1 LANGUAGES CXX C)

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

# --- Plugin Definition ---
juce_add_plugin(Broca
    COMPANY_NAME "Kijjaz"
    VERSION "0.1.1"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE "Kijj"
    PLUGIN_CODE "Broc"
    VST3_AUTO_MANIFEST FALSE
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "Broca"
    DESCRIPTION "Cortical Latent & Physical Vocal Tract Speech Resynthesizer"
)

# --- Sources ---
target_sources(Broca
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/UI/BrocaLookAndFeel.h
        Source/UI/BrocaVisualizer.h
        Source/Audio/BrocaPresets.h
        Source/DSP/BrocaModel.h
        Source/DSP/YinPitchTracker.h
        Source/DSP/CorticalEncoder.h
        Source/DSP/GlottalExciter.h
        Source/DSP/VocalTractWaveguide.h
        Source/DSP/BrocaEngine.h
)

target_include_directories(Broca
    PRIVATE
        Source
)

target_link_libraries(Broca
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_gui_basics
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
)

target_compile_definitions(Broca
    PUBLIC
        _USE_MATH_DEFINES
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

set_target_properties(Broca PROPERTIES
    BUILD_WITH_INSTALL_RPATH TRUE
    INSTALL_RPATH "@loader_path"
    JUCE_VST3_MANIFEST_FILE "OFF"
)

# --- Post-Build Signing (Apple Only) ---
if(APPLE)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/sign_plugin.sh")
        add_custom_command(TARGET Broca_VST3 POST_BUILD
            COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/sign_plugin.sh" "$<TARGET_FILE_DIR:Broca_VST3>/../../"
            COMMENT "Signing Broca VST3..."
        )

        if(TARGET Broca_AU)
            add_custom_command(TARGET Broca_AU POST_BUILD
                COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/sign_plugin.sh" "$<TARGET_FILE_DIR:Broca_AU>/../../"
                COMMENT "Signing Broca AU..."
            )
        endif()
    endif()
endif()

# --- Verification & Calibration Tools ---
add_executable(calibrate_broca tools/CalibratePresets.cpp)
target_include_directories(calibrate_broca PRIVATE Source)
target_compile_definitions(calibrate_broca PRIVATE _USE_MATH_DEFINES)

add_executable(test_broca_96k tools/TestSineSweep96k.cpp)
target_include_directories(test_broca_96k PRIVATE Source)
target_compile_definitions(test_broca_96k PRIVATE _USE_MATH_DEFINES)

add_executable(test_broca_pitch tools/TestPitchTracking.cpp)
target_include_directories(test_broca_pitch PRIVATE Source)
target_compile_definitions(test_broca_pitch PRIVATE _USE_MATH_DEFINES)

