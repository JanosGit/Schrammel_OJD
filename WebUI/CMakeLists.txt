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

# Builds the web UI with npm and Vite and embeds the result into the binary data target OJDWebUIData
# (namespace WebUIData). The plugin serves these files to its WebBrowserComponent, see OJDWebEditor.cpp.

# On Windows, npm is a batch file
find_program (NPM_EXECUTABLE NAMES npm.cmd npm)

if (NOT NPM_EXECUTABLE)
    message (FATAL_ERROR "npm wasn't found. The web UI needs Node.js (https://nodejs.org), or configure with -DOJD_WEB_UI=OFF to build the JUCE component editor instead.")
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
# index.css, e.g. a font or an image, list it here too.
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
        ${WEBUI_DIR}/vite.config.ts
        ${WEBUI_DIR}/tsconfig.json
        ${WEBUI_DIR}/../BinaryResources/Fonts/SourceCodePro-Regular.ttf
        ${WEBUI_DIR}/../BinaryResources/Graphics/backside.svg
        ${WEBUI_DIR}/../BinaryResources/Graphics/grommet-icons/settings-option.svg
        ${WEBUI_SOURCES}
    WORKING_DIRECTORY ${WEBUI_DIR}
    COMMENT "Building the web UI"
    VERBATIM)

juce_add_binary_data (OJDWebUIData
    HEADER_NAME WebUIData.h
    NAMESPACE WebUIData
    SOURCES ${WEBUI_OUTPUT_FILES})

if (UNIX AND NOT APPLE)
    set_target_properties (OJDWebUIData
        PROPERTIES
            POSITION_INDEPENDENT_CODE TRUE)
endif()
