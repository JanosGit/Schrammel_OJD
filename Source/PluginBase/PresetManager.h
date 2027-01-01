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

#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>

namespace jb
{

/**
 * Stores and restores the state of a plugin and manages its presets, which are files in the presetDirectory.
 *
 * It sends a change message when the list of presets, the current preset or its modified state have changed, so that an
 * editor can update its preset menu.
 */
class StateAndPresetManager : public  juce::ChangeBroadcaster,
                              private juce::AudioProcessorValueTreeState::Listener
{
public:
    StateAndPresetManager (juce::AudioProcessor& processorToCotrol,
                           juce::AudioProcessorValueTreeState& apvts,
                           juce::StringArray&& managedParameters);

    ~StateAndPresetManager() override;

    juce::StringArray getPresetList();

    /**
        The name of the preset loaded or saved last, or an empty string if there was none. After restoring a session, a
        preset with this name doesn't have to exist.
     */
    juce::String getCurrentPresetName();

    /** Returns true if a parameter was changed since the current preset was loaded or saved */
    bool isCurrentPresetModified() const { return currentPresetWasModified; }

    bool loadPreset (const juce::String& presetName);

    /**
        Saves the current state as a preset and makes it the current one. An existing preset with this name is replaced.
        Fails with a message for the user if the name contains characters that are not allowed in file names, or if the file
        can't be written. The current preset stays the same then.
     */
    juce::Result savePreset (const juce::String& presetName);

    void getStateInformation (juce::MemoryBlock& destData);
    void setStateInformation (const void* data, int sizeInBytes);

    static const juce::File presetDirectory;
private:
    template <class ParameterProvider>
    friend class PluginAudioProcessorBase;

    static const juce::Identifier presetNameID;

    static juce::Array<juce::File>             presetFilesAvailable;
    static juce::Array<StateAndPresetManager*> allManagers;
    static juce::CriticalSection               sharedResourcesLock;

    juce::AudioProcessor&               processor;
    juce::AudioProcessorValueTreeState& parameters;
    juce::CriticalSection               parametersLock;
    bool                                presetLoadingInProgress = false;

    using NameFileMapping = std::pair<juce::String, const juce::File>;
    std::vector<NameFileMapping> presets;
    juce::String                 currentPresetName;
    std::atomic<bool>            currentPresetWasModified { false };
    juce::CriticalSection        localResourcesLock;

    const juce::File findPresetFile (const juce::String& presetNameToLookFor);

    juce::Result storePreset (const juce::String& presetName);

    void presetFilesAvailableChanged();

    void parameterChanged (const juce::String &parameterID, float /* newValue */) override;
    void modifiedCurrentPreset();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StateAndPresetManager)
};

}
