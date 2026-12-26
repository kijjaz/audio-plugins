cmake_minimum_required(VERSION 3.22)

project(Teppanyaki VERSION 0.0.2 LANGUAGES CXX C)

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

# --- Photorealistic 1960s Broadcast & Multi-Alloy Hardware Assets ---
juce_add_binary_data(TeppanyakiAssets
    SOURCES
        "Assets/teppanyaki_chassis.jpg"
        "Assets/strain_meter_bezel.jpg"
        "Assets/damper_motor_window.jpg"
        "Assets/sheet_steel_140.jpg"
        "Assets/sheet_gold_240.jpg"
        "Assets/sheet_titanium.jpg"
        "Assets/sheet_bronze.jpg"
)

# --- Plugin Definition ---
juce_add_plugin(Teppanyaki
    COMPANY_NAME "Kijjaz"
    VERSION "0.0.2"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE "Kijj"
    PLUGIN_CODE "TpYk"
    VST3_AUTO_MANIFEST FALSE
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "Teppanyaki"
    DESCRIPTION "Physical Kirchhoff-Love & Von Karman Nonlinear Multi-Alloy Plate Reverb"
)

# --- Sources ---
target_sources(Teppanyaki
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/DSP/TeppanyakiParams.h
        Source/DSP/TeppanyakiPresets.h
        Source/DSP/TeppanyakiFDTD.h
        Source/DSP/TeppanyakiAirHybrid.h
        Source/DSP/TeppanyakiEngine.h
        Source/UI/TeppanyakiLookAndFeel.h
        Source/UI/TeppanyakiPlateView.h
)

target_include_directories(Teppanyaki
    PRIVATE
        Source
)

target_link_libraries(Teppanyaki
    PRIVATE
        TeppanyakiAssets
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_basics
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

target_compile_definitions(Teppanyaki
    PUBLIC
        _USE_MATH_DEFINES
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

set_target_properties(Teppanyaki PROPERTIES
    BUILD_WITH_INSTALL_RPATH TRUE
    INSTALL_RPATH "@loader_path"
    JUCE_VST3_MANIFEST_FILE "OFF"
)

# --- Post-Build Signing (Apple Only) ---
if(APPLE)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/sign_plugin.sh")
        add_custom_command(TARGET Teppanyaki_VST3 POST_BUILD
            COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/sign_plugin.sh" "$<TARGET_FILE_DIR:Teppanyaki_VST3>/../../"
            COMMENT "Signing Teppanyaki VST3..."
        )

        if(TARGET Teppanyaki_AU)
            add_custom_command(TARGET Teppanyaki_AU POST_BUILD
                COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/sign_plugin.sh" "$<TARGET_FILE_DIR:Teppanyaki_AU>/../../"
                COMMENT "Signing Teppanyaki AU..."
            )
        endif()
    endif()
endif()

# --- Automated Loudness Calibration & 96 kHz Sample-Rate Invariance Suite ---
add_executable(calibrate_teppanyaki
    tools/CalibrateTeppanyaki.cpp
)
target_include_directories(calibrate_teppanyaki PRIVATE Source)
target_compile_definitions(calibrate_teppanyaki PRIVATE _USE_MATH_DEFINES)
