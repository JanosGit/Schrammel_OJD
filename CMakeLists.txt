cmake_minimum_required (VERSION 3.16)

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

# The web view based editor in WebUI replaces the JUCE component editor. It needs Node.js to build.
option (OJD_WEB_UI "Build the web view based editor instead of the JUCE component editor" ON)

# For working on the web UI: run `npm run dev` in WebUI and build with this option to see changes to the web UI
# in the plugin as soon as a file is saved. Only for local development, the plugin shows an empty page if the dev
# server isn't running.
option (OJD_WEB_UI_DEV_SERVER "Load the web UI from the Vite dev server at http://localhost:5173 instead of embedding it" OFF)

# If we are compiling for Mac OS we want to target OS versions down to 10.12. The web UI needs 10.13: JUCE serves
# the embedded web UI files through a WKURLSchemeHandler, which is only available from 10.13.
if (APPLE)
    if (OJD_WEB_UI)
        set (CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE INTERNAL "")
    else()
        set (CMAKE_OSX_DEPLOYMENT_TARGET "10.12" CACHE INTERNAL "")
    endif()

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

# The subdirectory contains its own CMakeLists that creates BinaryData targets containing graphics and fonts
add_subdirectory (BinaryResources)

if (OJD_WEB_UI)
    add_subdirectory (WebUI)
endif()

# Adding JSON
set (JSON_BuildTests OFF CACHE INTERNAL "")
set (JSON_Install OFF CACHE INTERNAL "")
add_subdirectory (Ext/JBPluginBase)
add_subdirectory (Ext/Resvg4JUCE)

if (NOT DEFINED COPY_PLUGIN_AFTER_BUILD)
    set (COPY_PLUGIN_AFTER_BUILD TRUE)
endif()

# Enabled in CI to keep the build free of warnings. Off by default so that local builds with other compiler
# versions are not broken by new warnings.
option (OJD_WARNINGS_AS_ERRORS "Treat compiler warnings in the OJD plugin targets as errors" OFF)

# JUCE's WebView2 code contains an && within || without parentheses. That's correct, but clang warns about it, and JUCE
# modules are compiled with the warning flags of the plugin targets. This can be removed once it's fixed in JUCE, see
# https://forum.juce.com/t/wlogical-op-parentheses-warning-in-juce-webbrowsercomponent-windows-cpp-when-building-with-clang-cl/70276
if (WIN32 AND OJD_WEB_UI)
    set_source_files_properties (${CMAKE_CURRENT_SOURCE_DIR}/Ext/JUCE/modules/juce_gui_extra/juce_gui_extra.cpp
        PROPERTIES
            COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:Clang>:-Wno-logical-op-parentheses>")
endif()

function (add_ojd_version format)

# The web UI needs the platform's web view: WebKit on Linux (in a subprocess), WebView2 on Windows, linked
# statically so that no WebView2Loader.dll has to be shipped next to the plugin
set (web_browser_args "")

if (OJD_WEB_UI)
    list (APPEND web_browser_args NEEDS_WEB_BROWSER TRUE)

    if (WIN32)
        list (APPEND web_browser_args NEEDS_WEBVIEW2 TRUE)
    endif()
endif()

# Add the plugin target itself
juce_add_plugin (OJD-${format}

        COMPANY_NAME Schrammel
        PRODUCT_NAME "OJD"

        COPY_PLUGIN_AFTER_BUILD ${COPY_PLUGIN_AFTER_BUILD}
        FORMATS ${format}

        ${web_browser_args}
        ${ARGN})

# We want to compile the plugin with C++14
target_compile_features (OJD-${format} PRIVATE cxx_std_14)

if (OJD_WARNINGS_AS_ERRORS)
    target_compile_options (OJD-${format} PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/WX,-Werror>)
endif()

# Gather some info regarding our git commit to inject them into a header file.
jb_add_git_version_info (OJD-${format})

# Adding all source files to the plugin target
target_sources (OJD-${format}
    PRIVATE
        Source/OJDPedalComponent.cpp
        Source/OJDAudioProcessorEditor.cpp
        Source/OJDMessageOfTheDay.cpp
        Source/OJDProcessor.cpp
        Source/OJDParameters.cpp)

if (OJD_WEB_UI)
    target_sources (OJD-${format}
        PRIVATE
            Source/OJDWebEditor.cpp)

    target_compile_definitions (OJD-${format}
        PUBLIC
            OJD_WEB_UI=1
            JUCE_WEB_BROWSER=1
            JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1)

    if (OJD_WEB_UI_DEV_SERVER)
        target_compile_definitions (OJD-${format}
            PUBLIC
                OJD_WEB_UI_DEV_SERVER_URL="http://localhost:5173/")
    endif()

    target_link_libraries (OJD-${format}
        PRIVATE
            OJDWebUIData)
else()
    target_compile_definitions (OJD-${format}
        PUBLIC
            OJD_WEB_UI=0
            JUCE_WEB_BROWSER=0)
endif()

target_compile_definitions (OJD-${format}
    PUBLIC
        DONT_SET_USING_JUCE_NAMESPACE=1
        JUCE_USE_CURL=0
        JUCE_STRICT_REFCOUNTEDPTR=1
        JUCE_VST3_CAN_REPLACE_VST2=0
        JB_INCLUDE_JSON=1)

target_link_libraries (OJD-${format}
    PRIVATE
        # JUCE Modules
        juce::juce_dsp

        # Custom modules
        jb_plugin_base
        jb::Resvg4JUCE

        # JSON dependncy in plugin base
        nlohmann_json::nlohmann_json

        # Binary Data
        EmbeddedBinaryData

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

if (UNIX AND NOT APPLE)
    set_target_properties (EmbeddedBinaryData
        PROPERTIES
            POSITION_INDEPENDENT_CODE TRUE)
endif()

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
