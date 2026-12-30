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

#include <fstream>
#include "PresetManager.h"
#include "SettingsManager.h"

namespace jb
{

    juce::File SettingsManager::getSettingsFile()
    {
        return StateAndPresetManager::presetDirectory.getChildFile ("Settings.json");
    }

    SettingsManager::SettingsManager()
    {
        const auto settingsFile = getSettingsFile();

        if (!settingsFile.existsAsFile())
        {
            auto result = settingsFile.create();
            jassertquiet (result.wasOk());
            return;
        }

        std::ifstream settingsFileStream (settingsFile.getFullPathName().toStdString());

        // load the settings from the file stream
        if (settingsFileStream.is_open())
        {
            try
            {
                settingsFileStream >> settings;
            }
            catch (const std::exception& e)
            {
                DBG ("Error reading settings file: " << e.what());

                settingsFileStream.close();

                settingsFile.deleteFile();
                settingsFile.create();

                return;
            }

            settingsFileStream.close();
        }
    }

    SettingsManager::~SettingsManager()
    {
        if (settingsWereWritten)
        {
            // Open in truncate mode to clear the file before writing new content
            std::ofstream settingsFileStream (getSettingsFile().getFullPathName().toStdString(), std::ios::trunc);

            if (settingsFileStream.is_open())
            {
                try
                {
                    settingsFileStream << settings;
                }
                catch (const std::exception& e)
                {
                    DBG ("Error writing settings file: " << e.what());
                }

                settingsFileStream.close();
            }
        }

        clearSingletonInstance();
    }

    bool SettingsManager::settingExists (const juce::String &id)
    {
        return settings.contains (id.toStdString());
    }

    bool SettingsManager::getBoolSetting           (const juce::String &id, bool defaultVal)                { return getSetting (id, defaultVal); }
    int64_t SettingsManager::getInt64Setting       (const juce::String &id, int64_t defaultVal)             { return getSetting (id, defaultVal); }
    double SettingsManager::getDoubleSetting       (const juce::String &id, double defaultVal)              { return getSetting (id, defaultVal); }
    juce::String SettingsManager::getStringSetting (const juce::String &id, const juce::String &defaultVal)
    {
        const auto s = id.toStdString();

        if (settings.contains (s))
            return settings[s].get<std::string>();

        return defaultVal;
    }

    void SettingsManager::writeSetting (const juce::String &id, bool val)    { setSetting (id, val); }
    void SettingsManager::writeSetting (const juce::String &id, int64_t val) { setSetting (id, val); }
    void SettingsManager::writeSetting (const juce::String &id, double val)  { setSetting (id, val); }
    void SettingsManager::writeSetting (const juce::String &id, const juce::String& val)
    {
        settings[id.toStdString()] = val.toStdString();
        settingsWereWritten = true;
    }

    template <typename T>
    T SettingsManager::getSetting (const juce::String &id, T defaultValue)
    {
        const auto s = id.toStdString();

        if (settings.contains (s))
            return settings[s].get<T>();

        return defaultValue;
    }

    template <typename T>
    void SettingsManager::setSetting (const juce::String &id, T value)
    {
        settings[id.toRawUTF8()] = value;
        settingsWereWritten = true;
    }

    JUCE_IMPLEMENT_SINGLETON (SettingsManager)
}