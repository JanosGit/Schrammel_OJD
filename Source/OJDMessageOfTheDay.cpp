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

#include "OJDMessageOfTheDay.h"
#include "PluginBase/SettingsManager.h"

static const char* const welcomeMessage =
    R"(Welcome!

Thanks for downloading the OJD. It's a completely free and open source distortion plugin, modeled after a well known analogue guitar effects pedal.

For best sounding results, I suggest you to put this somewhere before your guitar amp (plugin) and before reverb, delay and modulation plugins, just as you would place a real pedal on your pedal board. Being creative and using it somewhere else in your chain is possible too but be prepared that this will cause a lot of sharp high frequencies.

There are two basic sound characteristics you can select with the upper mid slide switch. The LP mode gives you a warmer tone with slightly less gain, the HP mode boost some higher frequencies, leading to a more aggressive distortion with some more gain. Just play around with the knobs until you find a setting you like. So, let's go!)";

std::optional<OJDMessage> getMessageToShow (OJDAudioProcessor& processor, int timeoutMilliseconds)
{
    const juce::String motdVersion = "LastMOTDVersionDisplayed";
    auto& settingsManager = *jb::SettingsManager::getInstance();

    if (! settingsManager.settingExists (motdVersion))
    {
        settingsManager.writeSetting (motdVersion, static_cast<int64_t> (0));
        return OJDMessage { welcomeMessage, juce::URL ("https://schrammel.io") };
    }

    auto messages = processor.getMessageOfTheDay (timeoutMilliseconds);

    if (! messages.has_value())
        return std::nullopt;

    if (auto& update = messages->updateMessage)
        return OJDMessage { "OJD Update Available\nInstalled version: " JucePlugin_VersionString "\n\n" + update->text, update->link };

    if (auto& general = messages->generalMessage)
    {
        settingsManager.writeSetting (motdVersion, general->version);
        return OJDMessage { "Info\n\n" + general->text, general->link };
    }

    return std::nullopt;
}
