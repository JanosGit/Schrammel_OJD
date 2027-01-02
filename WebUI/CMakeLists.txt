cmake_minimum_required (VERSION 3.22)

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

# Builds the web UI with npm and Vite and embeds the result into the binary data target OJDWebUIData
# (namespace WebUIData). The plugin serves these files to its WebBrowserComponent, see OJDWebEditor.cpp.

# On Windows, npm is a batch file
find_program (NPM_EXECUTABLE NAMES npm.cmd npm)

if (NOT NPM_EXECUTABLE)
    message (FATAL_ERROR "npm wasn't found. The web UI needs Node.js (https://nodejs.org).")
endif()

set (WEBUI_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set (WEBUI_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/dist)

# npm writes this file when installing the dependencies, so it marks node_modules as up to date with the lock file
set (WEBUI_NODE_MODULES_STAMP ${WEBUI_DIR}/node_modules/.package-lock.json)

add_custom_command (OUTPUT ${WEBUI_NODE_MODULES_STAMP}
    COMMAND ${NPM_EXECUTABLE} ci --no-audit --no-fund
    DEPENDS ${WEBUI_DIR}/package.json ${WEBUI_DIR}/package-lock.json
    WORKING_DIRECTORY ${WEBUI_DIR}
    COMMENT "Installing the web UI dependencies"
    VERBATIM)

# The output file names are fixed in vite.config.ts. If you add a file that Vite doesn't bundle into index.js or
# index.css, e.g. a font or an image, list it here too. vite.config.ts checks that the list is complete.
set (WEBUI_OUTPUT_FILES
    ${WEBUI_OUTPUT_DIR}/index.html
    ${WEBUI_OUTPUT_DIR}/assets/index.js
    ${WEBUI_OUTPUT_DIR}/assets/index.css
    ${WEBUI_OUTPUT_DIR}/assets/SourceCodePro-Regular.ttf
    ${WEBUI_OUTPUT_DIR}/assets/backside.svg
    ${WEBUI_OUTPUT_DIR}/assets/settings-option.svg)

file (GLOB_RECURSE WEBUI_SOURCES CONFIGURE_DEPENDS ${WEBUI_DIR}/src/*)

add_custom_command (OUTPUT ${WEBUI_OUTPUT_FILES}
    COMMAND ${NPM_EXECUTABLE} run build -- --outDir ${WEBUI_OUTPUT_DIR} --emptyOutDir
    DEPENDS
        ${WEBUI_NODE_MODULES_STAMP}
        ${WEBUI_DIR}/index.html
        ${WEBUI_DIR}/package.json
        ${WEBUI_DIR}/scripts/checkSvgIds.mjs
        ${WEBUI_DIR}/vite.config.ts
        ${WEBUI_DIR}/tsconfig.json
        ${WEBUI_DIR}/tsconfig.node.json
        ${WEBUI_SOURCES}
    WORKING_DIRECTORY ${WEBUI_DIR}
    COMMENT "Building the web UI"
    VERBATIM)

# The editor needs the size of the window before the page is loaded, so make the values in window-size.css available to
# the C++ code as WebUILayout.h
set (WEBUI_WINDOW_SIZE_FILE ${WEBUI_DIR}/src/window-size.css)
file (READ ${WEBUI_WINDOW_SIZE_FILE} WEBUI_WINDOW_SIZE_CSS)

# Run CMake again when a value has changed
set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${WEBUI_WINDOW_SIZE_FILE})

function (webui_read_css_property name unit output_variable)
    if (NOT WEBUI_WINDOW_SIZE_CSS MATCHES "--${name}: *([0-9]+(\\.[0-9]+)?)${unit};")
        message (FATAL_ERROR "${WEBUI_WINDOW_SIZE_FILE} has no valid value for --${name}")
    endif()

    set (${output_variable} ${CMAKE_MATCH_1} PARENT_SCOPE)
endfunction()

webui_read_css_property (preset-bar-height    "px" WEBUI_PRESET_BAR_HEIGHT)
webui_read_css_property (content-min-height   "px" WEBUI_CONTENT_MIN_HEIGHT)
webui_read_css_property (content-aspect-ratio ""   WEBUI_CONTENT_ASPECT_RATIO)

configure_file (WebUILayout.h.in ${CMAKE_CURRENT_BINARY_DIR}/Layout/WebUILayout.h @ONLY)

juce_add_binary_data (OJDWebUIData
    HEADER_NAME WebUIData.h
    NAMESPACE WebUIData
    SOURCES ${WEBUI_OUTPUT_FILES})

target_include_directories (OJDWebUIData INTERFACE ${CMAKE_CURRENT_BINARY_DIR}/Layout)

if (UNIX AND NOT APPLE)
    set_target_properties (OJDWebUIData
        PROPERTIES
            POSITION_INDEPENDENT_CODE TRUE)
endif()
