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

# Adds the helper target jb_create_git_version, which generates a source file that contains strings describing the current
# commit hash, commit tag and branch name. This file is compiled into a tiny static library jb_git_version, which the target
# is then linked against. The strings are declared in Source/PluginBase/GitVersion.h.
set (OJD_GIT_VERSION_SCRIPT ${CMAKE_CURRENT_LIST_DIR}/generateGitVersion.cmake)

macro (jb_add_git_version_info TARGET_NAME)
    # Some generators don't like if this file doesn't exist right away
    file (TOUCH ${CMAKE_CURRENT_BINARY_DIR}/gitVersion.cpp)

    # This custom target creates the actual file
    add_custom_target (jb_create_git_version-${TARGET_NAME}
            COMMAND ${CMAKE_COMMAND} -DOUT_DIR=${CMAKE_CURRENT_BINARY_DIR} -P ${OJD_GIT_VERSION_SCRIPT}
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

    # This compiles the file into a simple static library
    add_library (jb_git_version-${TARGET_NAME} STATIC
            ${CMAKE_CURRENT_BINARY_DIR}/gitVersion.cpp)

    # This makes sure that the file is created before it gets compiled
    add_dependencies (jb_git_version-${TARGET_NAME} jb_create_git_version-${TARGET_NAME})

    target_link_libraries (${TARGET_NAME}
       PRIVATE
            jb_git_version-${TARGET_NAME})
endmacro()
