cmake_minimum_required(VERSION 3.22)

project(FriedTofu VERSION 1.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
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

juce_add_plugin(FriedTofu
    COMPANY_NAME "Kijjaz"
    VERSION "1.1.0"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE "Kijj"
    PLUGIN_CODE "FrTf"
    VST3_AUTO_MANIFEST FALSE
    FORMATS ${FORMATS}
    PRODUCT_NAME "Fried Tofu"
    DESCRIPTION "Reactive WDF Diode Clipper & Analog Saturation"
)

target_sources(FriedTofu
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/DSP/DiodeModels.h
        Source/DSP/WDFDiodeClipper.h
        Source/DSP/WDFDiodeClipper.cpp
        Source/DSP/FriedTofuEngine.h
        Source/DSP/FriedTofuPresets.h
        Source/UI/LookAndFeel.h
        Source/UI/LookAndFeel.cpp
        Source/UI/ScopeComponent.h
        Source/UI/ScopeComponent.cpp
        Source/UI/TransferCurveComponent.h
        Source/UI/TransferCurveComponent.cpp
)

target_include_directories(FriedTofu PRIVATE Source)

target_compile_definitions(FriedTofu
    PUBLIC
        _USE_MATH_DEFINES
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(FriedTofu
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# --- Automated Calibration & 96 kHz Sample-Rate Invariance Suite ---
add_executable(calibrate_fried_tofu
    tools/CalibrateFriedTofu.cpp
    Source/DSP/WDFDiodeClipper.cpp
)
target_include_directories(calibrate_fried_tofu PRIVATE Source)
target_compile_definitions(calibrate_fried_tofu PRIVATE _USE_MATH_DEFINES)
