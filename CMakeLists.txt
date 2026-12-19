cmake_minimum_required(VERSION 3.22)
project(jp8 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(JUCE_DIR "D:/work/_deps/juce" CACHE PATH "JUCE source tree")
set(JUCE_BUILD_HELPER_TOOLS ON CACHE BOOL "" FORCE)
add_subdirectory(${JUCE_DIR} juce_build)

if(TARGET juceaide AND NOT TARGET juce::juceaide)
    add_executable(juce::juceaide IMPORTED GLOBAL)
    set_target_properties(juce::juceaide PROPERTIES
        IMPORTED_LOCATION "${CMAKE_BINARY_DIR}/juce_build/extras/Build/juceaide/juceaide_artefacts/Release/juceaide.exe")
endif()

if(MSVC)
    add_compile_options(/fp:fast /arch:AVX2 /utf-8 $<$<CONFIG:Release>:/O2>)
endif()

juce_add_plugin(Jp8Plugin
    COMPANY_NAME "Seater Saturn"
    PLUGIN_MANUFACTURER_CODE Satr
    PLUGIN_CODE Jp8x
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_NAME "JUPITER-8")

target_sources(Jp8Plugin PRIVATE
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Dsp/Jp8Engine.cpp
    Source/Dsp/Jp8Presets.cpp)

target_include_directories(Jp8Plugin PRIVATE Source Source/Dsp Source/Plugin)

target_compile_definitions(Jp8Plugin PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_APPLICATION_NAME_STRING="JUPITER-8"
    JUCE_APPLICATION_VERSION_STRING="1.0.0")

target_link_libraries(Jp8Plugin PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags)

if(TARGET juceaide)
    add_dependencies(Jp8Plugin juceaide)
    if(TARGET Jp8Plugin_VST3)
        add_dependencies(Jp8Plugin_VST3 juceaide)
    endif()
endif()

# Offline DSP test binary (plain MSVC build, no JUCE)
add_executable(jp8_tests
    Tools/jp8_tests.cpp
    Source/Dsp/Jp8Engine.cpp
    Source/Dsp/Jp8Presets.cpp)
target_include_directories(jp8_tests PRIVATE Source/Dsp)

# UI snapshot helper: renders the editor offscreen into a PNG (needs JUCE GUI)
juce_add_console_app(Jp8Shot PRODUCT_NAME "jp8_shot")
target_sources(Jp8Shot PRIVATE
    Tools/shot.cpp
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Dsp/Jp8Engine.cpp
    Source/Dsp/Jp8Presets.cpp)
target_include_directories(Jp8Shot PRIVATE Source Source/Dsp Source/Plugin)
target_compile_definitions(Jp8Shot PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_APPLICATION_NAME_STRING="jp8_shot"
    JUCE_APPLICATION_VERSION_STRING="1.0.0")
target_link_libraries(Jp8Shot PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags)

# Minimal GUI host: loads the installed VST3 and opens its real editor window
juce_add_console_app(Jp8MiniHost PRODUCT_NAME "jp8_minihost")
target_sources(Jp8MiniHost PRIVATE Tools/minihost.cpp)
target_include_directories(Jp8MiniHost PRIVATE Source Source/Dsp Source/Plugin)
target_compile_definitions(Jp8MiniHost PRIVATE
    JUCE_PLUGINHOST_VST3=1
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_APPLICATION_NAME_STRING="jp8_minihost"
    JUCE_APPLICATION_VERSION_STRING="1.0.0")
target_link_libraries(Jp8MiniHost PRIVATE
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags)

# Host smoke test: loads the installed VST3 via JUCE VST3PluginFormat and renders audio
juce_add_console_app(Jp8HostTest PRODUCT_NAME "jp8_hosttest")
target_sources(Jp8HostTest PRIVATE Tools/hosttest.cpp)
target_include_directories(Jp8HostTest PRIVATE Source Source/Dsp Source/Plugin)
target_compile_definitions(Jp8HostTest PRIVATE
    JUCE_PLUGINHOST_VST3=1
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_APPLICATION_NAME_STRING="jp8_hosttest"
    JUCE_APPLICATION_VERSION_STRING="1.0.0")
target_link_libraries(Jp8HostTest PRIVATE
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags)