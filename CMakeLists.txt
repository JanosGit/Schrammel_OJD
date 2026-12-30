cmake_minimum_required (VERSION 3.22)

#[[

This file is part of the Schrammel OJD audio plugin.
Copyright (C) 2020  Janos Buttgereit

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

# If we are using MSVC we want dynamic runtime linkage
if (WIN32)
    set (CMAKE_GENERATOR_TOOLSET ClangCL)
    set (CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
endif()

# For working on the web UI: run `npm run dev` in WebUI and build with this option to see changes to the web UI
# in the plugin as soon as a file is saved. Only for local development, the plugin shows an empty page if the dev
# server isn't running.
option (OJD_WEB_UI_DEV_SERVER "Load the web UI from the Vite dev server at http://localhost:5173 instead of embedding it" OFF)

# If we are compiling for Mac OS we want to target OS versions down to 10.13. The web UI doesn't work on older versions:
# JUCE serves the embedded web UI files through a WKURLSchemeHandler, which is only available from 10.13.
if (APPLE)
    set (CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE INTERNAL "")

    # Build universal binaries by default. This has to be a cache variable, a normal variable would be removed
    # when project() creates the cache entry during the first configure, resulting in a build for the host
    # architecture only. Pass e.g. -DCMAKE_OSX_ARCHITECTURES=arm64 to override.
    if (NOT CMAKE_OSX_ARCHITECTURES)
        set (CMAKE_OSX_ARCHITECTURES x86_64 arm64 CACHE STRING "Architectures to build for" FORCE)
    endif()
endif()

project (SCHRAMMEL_OJD VERSION 0.9.9)

# Adding JUCE
add_subdirectory (Ext/JUCE)

# The web view based UI. Its CMakeLists creates the binary data target OJDWebUIData. It needs Node.js to build.
add_subdirectory (WebUI)

# Adding JSON
set (JSON_BuildTests OFF CACHE INTERNAL "")
set (JSON_Install OFF CACHE INTERNAL "")
add_subdirectory (Ext/json)

# Makes the git commit and branch available to the C++ code
include (CMake/GitVersion.cmake)

if (NOT DEFINED COPY_PLUGIN_AFTER_BUILD)
    set (COPY_PLUGIN_AFTER_BUILD TRUE)
endif()

# Enabled in CI to keep the build free of warnings. Off by default so that local builds with other compiler
# versions are not broken by new warnings.
option (OJD_WARNINGS_AS_ERRORS "Treat compiler warnings in the OJD plugin targets as errors" OFF)

# JUCE's WebView2 code contains an && within || without parentheses. That's correct, but clang warns about it, and JUCE
# modules are compiled with the warning flags of the plugin targets. This can be removed once it's fixed in JUCE, see
# https://forum.juce.com/t/wlogical-op-parentheses-warning-in-juce-webbrowsercomponent-windows-cpp-when-building-with-clang-cl/70276
if (WIN32)
    set_source_files_properties (${CMAKE_CURRENT_SOURCE_DIR}/Ext/JUCE/modules/juce_gui_extra/juce_gui_extra.cpp
        PROPERTIES
            COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:Clang>:-Wno-logical-op-parentheses>")
endif()

function (add_ojd_version format)

# The web UI needs the platform's web view: WebKit on Linux (in a subprocess), WebView2 on Windows, linked
# statically so that no WebView2Loader.dll has to be shipped next to the plugin
set (web_browser_args NEEDS_WEB_BROWSER TRUE)

if (WIN32)
    list (APPEND web_browser_args NEEDS_WEBVIEW2 TRUE)
endif()

# Add the plugin target itself
juce_add_plugin (OJD-${format}

        COMPANY_NAME Schrammel
        PRODUCT_NAME "OJD"

        COPY_PLUGIN_AFTER_BUILD ${COPY_PLUGIN_AFTER_BUILD}
        FORMATS ${format}

        ${web_browser_args}
        ${ARGN})

# We want to compile the plugin with C++23
target_compile_features (OJD-${format} PRIVATE cxx_std_23)

if (OJD_WARNINGS_AS_ERRORS)
    target_compile_options (OJD-${format} PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/WX,-Werror>)
endif()

# Gather some info regarding our git commit to inject them into a header file.
jb_add_git_version_info (OJD-${format})

# Adding all source files to the plugin target
target_sources (OJD-${format}
    PRIVATE
        Source/OJDMessageOfTheDay.cpp
        Source/OJDParameters.cpp
        Source/OJDProcessor.cpp
        Source/OJDWebEditor.cpp
        Source/PluginBase/PresetManager.cpp
        Source/PluginBase/SettingsManager.cpp)

if (OJD_WEB_UI_DEV_SERVER)
    target_compile_definitions (OJD-${format}
        PUBLIC
            OJD_WEB_UI_DEV_SERVER_URL="http://localhost:5173/")
endif()

target_compile_definitions (OJD-${format}
    PUBLIC
        DONT_SET_USING_JUCE_NAMESPACE=1
        JUCE_USE_CURL=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_STRICT_REFCOUNTEDPTR=1
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries (OJD-${format}
    PRIVATE
        # JUCE Modules
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra

        # Used for the settings file
        nlohmann_json::nlohmann_json

        # Binary Data
        OJDWebUIData

        # Recommended flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
        juce::juce_recommended_config_flags)

if (UNIX AND NOT APPLE)
    set_target_properties (OJD-${format}
        PROPERTIES
            POSITION_INDEPENDENT_CODE TRUE)

    set_target_properties (jb_git_version-OJD-${format}
        PROPERTIES
            POSITION_INDEPENDENT_CODE TRUE)
endif()

endfunction()

add_ojd_version (VST3
        # A four-character manufacturer id with at least one upper-case character
        PLUGIN_MANUFACTURER_CODE Srml
        # A unique four-character plugin id with at least one upper-case character
        PLUGIN_CODE SOJD

        # When the OJD was released, there was a bug in JUCE that wrongly reported the plugin code "proj". Applying this
        # to not break existing sessions
        USE_LEGACY_COMPATIBILITY_PLUGIN_CODE TRUE

        VST3_CATEGORIES Fx Distortion)

if (APPLE)
add_ojd_version (AU
        # A four-character manufacturer id with at least one upper-case character
        PLUGIN_MANUFACTURER_CODE Srml
        # A unique four-character plugin id with at least one upper-case character
        PLUGIN_CODE Sojd

        AU_MAIN_TYPE kAudioUnitType_Effect)
endif()

# AAX is available on macOS and Windows. JUCE comes with the AAX SDK, which can be used under the terms of the GPLv3.
if (APPLE OR WIN32)
add_ojd_version (AAX
        # A four-character manufacturer id with at least one upper-case character
        PLUGIN_MANUFACTURER_CODE Srml
        # A unique four-character plugin id with at least one upper-case character
        PLUGIN_CODE Sojd

        AAX_IDENTIFIER io.schrammel.ojd
        AAX_CATEGORY AAX_ePlugInCategory_Harmonic)
endif()

add_library (OJD-ALL_FORMATS INTERFACE)
target_link_libraries (OJD-ALL_FORMATS
    INTERFACE
        OJD-AU_AU
        OJD-VST3_VST3
        OJD-AAX_AAX)

# The unit tests need Catch2 3 to be installed, so they are off by default. See Test/CMakeLists.txt.
option (OJD_BUILD_TESTS "Build the unit tests" OFF)

if (OJD_BUILD_TESTS)
    enable_testing()
    add_subdirectory (Test)
endif()
