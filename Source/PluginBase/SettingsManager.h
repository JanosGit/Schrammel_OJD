/*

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

 */

#pragma once

#include <juce_events/juce_events.h>

JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wswitch-enum")
#include <nlohmann/json.hpp>
JUCE_END_IGNORE_WARNINGS_GCC_LIKE

namespace jb
{

class SettingsManager : public juce::DeletedAtShutdown
{
public:
    SettingsManager();

    ~SettingsManager() override;

    bool settingExists (const juce::String& id) const;

    bool getBoolSetting (const juce::String& id, bool defaultVal) const;
    int64_t getInt64Setting (const juce::String& id, int64_t defaultVal) const;
    double getDoubleSetting (const juce::String& id, double defaultVal) const;
    juce::String getStringSetting (const juce::String& id, const juce::String& defaultVal) const;

    void writeSetting (const juce::String& id, bool val);
    void writeSetting (const juce::String& id, int64_t val);
    void writeSetting (const juce::String& id, double val);
    void writeSetting (const juce::String& id, const juce::String& val);

    JUCE_DECLARE_SINGLETON (SettingsManager, false)
private:
    /** Returns the file the settings are stored in.

        Not a static member, as it depends on StateAndPresetManager::presetDirectory, which is initialised in another
        file.
     */
    static juce::File getSettingsFile();

    nlohmann::json settings;
    bool settingsWereWritten = false;

    template <typename T>
    T getSetting (const juce::String& id, T defaultValue) const;
    template <typename T>
    void setSetting (const juce::String& id, T value);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SettingsManager)
};
} // namespace jb
