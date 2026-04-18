cmake_minimum_required(VERSION 3.22)

project(LeapPadSoundFontInstrument VERSION 0.1.4 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment target")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build architectures")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(JUCE_DIR "/Users/user/Documents/Fabric/JUCE" CACHE PATH "Path to the JUCE checkout")

if (NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE_DIR must point to a JUCE checkout. Current value: ${JUCE_DIR}")
endif()

add_subdirectory("${JUCE_DIR}" JUCE)

juce_add_binary_data(LeapPadSoundFontData
    SOURCES
        Assets/Leap-Font__complete_set_.sf2
        Assets/Learning_Screen.sf2
        Assets/My_First_LeapPad.sf2
        Assets/LeapPad_Mainstream___Imagination_Desk.sf2
)

juce_add_plugin(LeapPadSoundFontInstrument
    COMPANY_NAME "SoundFont Lab"
    BUNDLE_ID "com.soundfontlab.leappad.instrument"
    VERSION ${PROJECT_VERSION}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE SfLb
    PLUGIN_CODE LpSf
    FORMATS AU Standalone
    PRODUCT_NAME "LeapPad SoundFont Instrument"
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
)

target_sources(LeapPadSoundFontInstrument
    PRIVATE
        src/PluginEditor.cpp
        src/PluginEditor.h
        src/PluginProcessor.cpp
        src/PluginProcessor.h
)

target_compile_definitions(LeapPadSoundFontInstrument
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
)

target_link_libraries(LeapPadSoundFontInstrument
    PRIVATE
        LeapPadSoundFontData
        juce::juce_audio_utils
        "-framework AudioToolbox"
        "-framework CoreAudio"
        "-framework CoreFoundation"
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

target_include_directories(LeapPadSoundFontInstrument
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

juce_generate_juce_header(LeapPadSoundFontInstrument)
