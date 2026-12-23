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

option(CONCERTINA_RELEASE_BUILD "Build an official release" OFF)

set(CONCERTINA_VERSION "${PROJECT_VERSION}")

if(NOT CONCERTINA_RELEASE_BUILD)
    string(APPEND CONCERTINA_VERSION "-dev")

    find_package(Git QUIET)

    if(Git_FOUND)
        execute_process(
            COMMAND ${GIT_EXECUTABLE} rev-list --count HEAD
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            OUTPUT_VARIABLE GIT_COMMIT_COUNT
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
            RESULT_VARIABLE GIT_COUNT_RESULT
        )

        execute_process(
            COMMAND ${GIT_EXECUTABLE} rev-parse --short=7 HEAD
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            OUTPUT_VARIABLE GIT_COMMIT_HASH
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
            RESULT_VARIABLE GIT_HASH_RESULT
        )

        if(GIT_COUNT_RESULT EQUAL 0 AND GIT_HASH_RESULT EQUAL 0)
            string(APPEND CONCERTINA_VERSION
                ".${GIT_COMMIT_COUNT}+${GIT_COMMIT_HASH}")
        endif()
    endif()
endif()

target_compile_definitions(Concertina PRIVATE
    CONCERTINA_VERSION="${CONCERTINA_VERSION}"
)

message(STATUS "Concertina version: ${CONCERTINA_VERSION}")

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
