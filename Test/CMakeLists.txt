#[[

This file is part of the Schrammel OJD audio plugin.
Copyright (C) 2026  Janos Buttgereit

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software Foundation,
Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301  USA

]]

# Unit tests for the DSP code, based on Catch2 3, which is expected to be installed on the system.
find_package (Catch2 3 REQUIRED)
include (Catch)

# An installed Catch2 is usually only built for the architecture and macOS version of the machine, so don't build a
# universal binary for older macOS versions here
if (APPLE)
    set (CMAKE_OSX_ARCHITECTURES ${CMAKE_HOST_SYSTEM_PROCESSOR})
    set (CMAKE_OSX_DEPLOYMENT_TARGET "")
endif()

# The processor references the editor, so it's needed to link the tests, along with the platform's web view
set (web_browser_args NEEDS_WEB_BROWSER TRUE)

if (WIN32)
    list (APPEND web_browser_args NEEDS_WEBVIEW2 TRUE)
endif()

juce_add_console_app (OJD-Tests
        PRODUCT_NAME "OJD-Tests"
        ${web_browser_args})

target_compile_features (OJD-Tests PRIVATE cxx_std_23)

# GCC assumes that memory has no defined content when a constructor starts, and would optimise away the writes the test
# for uninitialised members does before
target_compile_options (OJD-Tests PRIVATE $<$<CXX_COMPILER_ID:GNU>:-flifetime-dse=1>)

jb_add_git_version_info (OJD-Tests)

target_sources (OJD-Tests
    PRIVATE
        BypassTests.cpp
        Main.cpp
        MessageOfTheDayTests.cpp
        OJDProcessorTests.cpp
        PresetManagerTests.cpp
        ToneStackTests.cpp
        WaveshaperTests.cpp

        ../Source/OJDMessageOfTheDay.cpp
        ../Source/OJDParameters.cpp
        ../Source/OJDProcessor.cpp
        ../Source/OJDWebEditor.cpp
        ../Source/PluginBase/PresetManager.cpp
        ../Source/PluginBase/SettingsManager.cpp)

target_include_directories (OJD-Tests PRIVATE ../Source)

target_compile_definitions (OJD-Tests
    PRIVATE
        DONT_SET_USING_JUCE_NAMESPACE=1
        JUCE_USE_CURL=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_STRICT_REFCOUNTEDPTR=1

        # These are set by juce_add_plugin for the plugin targets. The manufacturer and the name are only used to build
        # the path of the presets and settings folder. With an absolute path as manufacturer, it's in the build folder,
        # so the tests don't touch the presets and settings of an installed OJD.
        JucePlugin_Manufacturer="${CMAKE_CURRENT_BINARY_DIR}/Presets"
        JucePlugin_Name="OJD"
        JucePlugin_VersionCode=1
        JucePlugin_VersionString="0.0.1"
        JucePlugin_WantsMidiInput=0
        JucePlugin_ProducesMidiOutput=0
        JucePlugin_IsMidiEffect=0)

target_link_libraries (OJD-Tests
    PRIVATE
        Catch2::Catch2

        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
        nlohmann_json::nlohmann_json
        OJDWebUIData

        juce::juce_recommended_warning_flags
        juce::juce_recommended_config_flags)

# The default timeout of five seconds for listing the tests might be too short on a busy build machine
catch_discover_tests (OJD-Tests DISCOVERY_TIMEOUT 60)
