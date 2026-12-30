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

# Inspired by https://www.mattkeeter.com/blog/2018-01-06-versioning/

execute_process(COMMAND git log --pretty=format:'%h' -n 1
        OUTPUT_VARIABLE GIT_REV
        ERROR_QUIET)

# Check whether we got any revision (which isn't
# always the case, e.g. when someone downloaded a zip
# file from Github instead of a checkout)
if ("${GIT_REV}" STREQUAL "")
    set(GIT_REV "N/A")
    set(GIT_TAG "N/A")
    set(GIT_BRANCH "N/A")
else()
    execute_process(
            COMMAND git describe --exact-match --tags
            OUTPUT_VARIABLE GIT_TAG ERROR_QUIET)
    execute_process(
            COMMAND git rev-parse --abbrev-ref HEAD
            OUTPUT_VARIABLE GIT_BRANCH)

    string (STRIP "${GIT_REV}" GIT_REV)
    string (SUBSTRING "${GIT_REV}" 1 7 GIT_REV)
    string (STRIP "${GIT_TAG}" GIT_TAG)
    string (STRIP "${GIT_BRANCH}" GIT_BRANCH)
endif()

set (VERSION "// Auto generated file

#include <string>
#include \"${CMAKE_CURRENT_LIST_DIR}/../Source/PluginBase/GitVersion.h\"

namespace ProjectInfo
{
    const std::string Git::commit = \"${GIT_REV}\";
    const std::string Git::tag    = \"${GIT_TAG}\";
    const std::string Git::branch = \"${GIT_BRANCH}\";
}")

if (EXISTS ${OUT_DIR}/gitVersion.cpp)
    file (READ ${OUT_DIR}/gitVersion.cpp PREVIOUS_VERSION)
else()
    set(PREVIOUS_VERSION "")
endif()

if (NOT "${VERSION}" STREQUAL "${PREVIOUS_VERSION}")
    file (WRITE ${OUT_DIR}/gitVersion.cpp "${VERSION}")
    message(STATUS "Updated gitVersion.cpp")
else()
    message(STATUS "gitVersion.cpp is up to date")
endif()
