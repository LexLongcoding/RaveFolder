cmake_minimum_required(VERSION 3.22)
project(RaveFolder VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: link the C++ runtime statically so the .vst3 runs without the VC++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# macOS: build a universal binary (Apple Silicon + Intel).
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "" FORCE)
endif()

# JUCE is downloaded automatically. To use a checkout you already have:
#   cmake -B build -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(RaveFolder
    COMPANY_NAME "RaveFolder"
    PLUGIN_MANUFACTURER_CODE Rvfd
    PLUGIN_CODE Rvf1
    PRODUCT_NAME "Rave Folder"
    FORMATS VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx Distortion
    COPY_PLUGIN_AFTER_BUILD FALSE)

set(RAVE_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/Parameters.h
    Source/Presets.h
    Source/DSP/Folder.h
    Source/DSP/RaveLfo.h
    Source/DSP/ScopeBuffer.h
    Source/UI/Theme.cpp
    Source/UI/Theme.h
    Source/UI/Controls.cpp
    Source/UI/Controls.h
    Source/UI/Displays.cpp
    Source/UI/Displays.h
    Source/UI/LightShow.cpp
    Source/UI/LightShow.h)

target_sources(RaveFolder PRIVATE ${RAVE_SOURCES})
target_include_directories(RaveFolder PRIVATE Source)

# Embedded fonts (SIL OFL 1.1 - see Resources/Fonts)
juce_add_binary_data(RaveFonts SOURCES
    Resources/Fonts/DecuDisplay-Black.ttf
    Resources/Fonts/ShareTechMono-Regular.ttf)

target_compile_definitions(RaveFolder PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

option(RAVE_HEADLESS_TEST_BUILD "Build without ALSA/JACK and optional X11 extensions (CI/test machines only)" OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    if(RAVE_HEADLESS_TEST_BUILD)
        target_compile_definitions(RaveFolder PUBLIC JUCE_ALSA=0 JUCE_JACK=0
            JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0)
    else()
        target_compile_definitions(RaveFolder PUBLIC JUCE_ALSA=1 JUCE_JACK=1)
    endif()
endif()

target_link_libraries(RaveFolder
    PRIVATE juce::juce_audio_utils
            juce::juce_dsp
            RaveFonts
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

# Optional tests: DSP checks, state round trip and an editor screenshot.
#   cmake -B build -DRAVE_BUILD_TESTS=ON && cmake --build build --target RaveFolderTests
option(RAVE_BUILD_TESTS "Build the test program" OFF)
if(RAVE_BUILD_TESTS)
    juce_add_console_app(RaveFolderTests PRODUCT_NAME "RaveFolderTests")
    target_sources(RaveFolderTests PRIVATE Tests/RaveFolderTests.cpp ${RAVE_SOURCES})
    target_include_directories(RaveFolderTests PRIVATE Source)
    target_compile_definitions(RaveFolderTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 RAVE_TESTING=1)
    if(RAVE_HEADLESS_TEST_BUILD)
        target_compile_definitions(RaveFolderTests PRIVATE JUCE_ALSA=0 JUCE_JACK=0
            JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0)
    endif()
    target_link_libraries(RaveFolderTests PRIVATE juce::juce_audio_utils juce::juce_dsp RaveFonts
                                                juce::juce_recommended_config_flags)
endif()
if(RAVE_BUILD_TESTS)
    juce_add_console_app(RaveFolderHostTest PRODUCT_NAME "RaveFolderHostTest")
    target_sources(RaveFolderHostTest PRIVATE Tests/HostTest.cpp)
    target_compile_definitions(RaveFolderHostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    if(RAVE_HEADLESS_TEST_BUILD)
        target_compile_definitions(RaveFolderHostTest PRIVATE JUCE_ALSA=0 JUCE_JACK=0
            JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0)
    endif()
    target_link_libraries(RaveFolderHostTest PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()
