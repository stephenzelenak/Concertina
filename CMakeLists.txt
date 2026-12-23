cmake_minimum_required(VERSION 3.25)
project(Concertina VERSION 0.2.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---- JUCE (fetched automatically; pin the tag to a known-good release) ---
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# ---- Plugin target -------------------------------------------------------
juce_add_plugin(Concertina
    COMPANY_NAME             "Software Concertina"
    BUNDLE_ID                "com.softwareconcertina.concertina"
    PLUGIN_NAME              "Concertina"
    PLUGIN_MANUFACTURER_CODE Scon
    PLUGIN_CODE              Ccrn
    FORMATS                  VST3 AU Standalone
    IS_SYNTH                 TRUE
    NEEDS_MIDI_INPUT         TRUE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    PLUGIN_AU_EXPORT_PREFIX  ConcertinaAU
    PRODUCT_NAME             "Concertina"
)

# ---- Generate JuceHeader.h -------------------------------------------
juce_generate_juce_header(Concertina)

# ---- Source files ----------------------------------------------------
target_sources(Concertina PRIVATE
    Source/Main.cpp
    Source/MainComponent.cpp
    Source/MainComponent.h
)

# ---- Compile definitions ---------------------------------------------
target_compile_definitions(Concertina PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

# ---- Link libraries --------------------------------------------------
target_link_libraries(Concertina
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
