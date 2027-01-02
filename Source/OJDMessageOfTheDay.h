/*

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

 */

#pragma once

#include <optional>
#include "OJDProcessor.h"

/** A message shown to the user when the editor is opened. */
struct OJDMessage
{
    juce::String text;
    juce::URL link;
};

/** Returns the message to show, if there is one.

    This is a welcome message when the plugin is used for the first time, an update notice or a general message from the
    server. Remembers which messages were returned, so call it only when the message is really going to be shown.

    Waits up to timeoutMilliseconds for the server's answer. With a timeout of 0 it returns immediately, so it can be
    called repeatedly without blocking the message thread.
 */
std::optional<OJDMessage> getMessageToShow (OJDAudioProcessor& processor, int timeoutMilliseconds);
