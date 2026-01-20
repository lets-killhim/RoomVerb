# ============================================
# ROOMVERB - CMAKE BUILD CONFIGURATION
# ============================================
# This file tells CMake how to build our audio plugin.
# CMake is a tool that generates the actual build files for your system.
#
# To build the plugin, run these commands in terminal:
#   mkdir build
#   cd build
#   cmake ..
#   cmake --build . --config Release

# Minimum CMake version required (3.22 works well with JUCE)
cmake_minimum_required(VERSION 3.22)

# ============================================
# PROJECT DEFINITION
# ============================================
# This names our project and specifies we're using C++
project(RoomVerb VERSION 1.0.0 LANGUAGES CXX)

# We need C++17 for modern JUCE features
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ============================================
# FIND JUCE
# ============================================
# JUCE is the framework that lets us build audio plugins.
# We look for it in the user's home directory where we installed it.
# If you installed JUCE somewhere else, change this path.

# Try to find JUCE in common locations
# Check for JUCE_PATH environment variable first (for CI builds)
if(DEFINED ENV{JUCE_PATH})
    set(JUCE_PATH "$ENV{JUCE_PATH}")
elseif(WIN32)
    # Default Windows location
    set(JUCE_PATH "C:/JUCE")
else()
    # Default macOS/Linux location
    set(JUCE_PATH "$ENV{HOME}/JUCE")
endif()

# Verify JUCE exists
if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
    message(FATAL_ERROR
        "JUCE not found at ${JUCE_PATH}\n"
        "Please either:\n"
        "  1. Clone JUCE to ${JUCE_PATH}: git clone https://github.com/juce-framework/JUCE.git ${JUCE_PATH}\n"
        "  2. Set JUCE_PATH environment variable to your JUCE installation\n"
        "  3. Pass -DJUCE_PATH=/path/to/JUCE to cmake")
endif()

# Add JUCE to our project
add_subdirectory(${JUCE_PATH} ${CMAKE_BINARY_DIR}/JUCE)

# ============================================
# PLUGIN CONFIGURATION
# ============================================
# juce_add_plugin creates our audio plugin with all the right settings.
# This is where we configure what kind of plugin we're making.

# Determine which formats to build based on platform
if(APPLE)
    set(PLUGIN_FORMATS VST3 AU)
else()
    set(PLUGIN_FORMATS VST3)
endif()

juce_add_plugin(RoomVerb
    # Basic plugin information
    COMPANY_NAME "YourName"                    # Change this to your name/company
    PLUGIN_MANUFACTURER_CODE Yrnm              # 4-character code for your company
    PLUGIN_CODE Rmvb                           # 4-character unique code for this plugin

    # What formats to build
    # VST3 works in FL Studio, Ableton, and most DAWs
    # AU (Audio Unit) is for Logic Pro and other Apple DAWs (macOS only)
    FORMATS ${PLUGIN_FORMATS}

    # Plugin type - we're making an effect (not an instrument)
    IS_SYNTH FALSE                             # This is NOT a synthesizer
    NEEDS_MIDI_INPUT FALSE                     # We don't need MIDI
    NEEDS_MIDI_OUTPUT FALSE                    # We don't output MIDI
    IS_MIDI_EFFECT FALSE                       # Not a MIDI effect

    # Plugin name as it appears in your DAW
    PRODUCT_NAME "RoomVerb"

    # Description
    DESCRIPTION "Physically-modeled room reverb"
)

# ============================================
# SOURCE FILES
# ============================================
# Tell CMake which source code files make up our plugin.
# As we add more files (like DSP code), we'll add them here.

target_sources(RoomVerb
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        # DSP headers are included via PluginProcessor.h
        # They are header-only so no .cpp files needed
)

# ============================================
# INCLUDE DIRECTORIES
# ============================================
# Tell the compiler where to find our header files
target_include_directories(RoomVerb
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

# ============================================
# JUCE MODULES
# ============================================
# JUCE is organized into modules. We need to tell it which ones we're using.
# - juce_audio_processors: Core plugin functionality
# - juce_audio_utils: Helper classes for audio
# - juce_gui_basics: Basic UI components (sliders, buttons, etc.)
# - juce_dsp: Digital signal processing (filters, etc.)

target_link_libraries(RoomVerb
    PRIVATE
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_gui_basics
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# ============================================
# PREPROCESSOR DEFINITIONS
# ============================================
# These are settings that get passed to the compiler.
# JUCE_WEB_BROWSER=0 disables web browser component (we don't need it)
# JUCE_USE_CURL=0 disables CURL (we don't need network features)

target_compile_definitions(RoomVerb
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)
