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

#include "PresetManager.h"

#ifndef JB_PRESET_FILE_EXTENSION
#define JB_PRESET_FILE_EXTENSION "xml"
#endif

using juce::File;

namespace jb
{
StateAndPresetManager::StateAndPresetManager (juce::AudioProcessor& processorToControl,
                                              juce::AudioProcessorValueTreeState& apvts,
                                              juce::StringArray&& managedParameters)
  : processor  (processorToControl),
    parameters (apvts)
{
    if (!presetDirectory.exists())
        presetDirectory.createDirectory();

    const auto fileExtensionWildcard = juce::String ("*.") + juce::String (JB_PRESET_FILE_EXTENSION);

    auto allPresetsFound = presetDirectory.findChildFiles (File::TypesOfFileToFind::findFiles, false, fileExtensionWildcard);

    {
        juce::ScopedLock scopedLock (sharedResourcesLock);
        if (allPresetsFound != presetFilesAvailable)
        {
            presetFilesAvailable = allPresetsFound;

            for (auto* man : allManagers)
                man->presetFilesAvailableChanged();
        }

        allManagers.add (this);
        presetFilesAvailableChanged();
    }

    for (juce::StringRef p : managedParameters)
        apvts.addParameterListener (p, this);
}

StateAndPresetManager::~StateAndPresetManager()
{
    allManagers.removeAllInstancesOf (this);
}

bool StateAndPresetManager::loadPreset (const juce::String& presetName)
{
    juce::ScopedLock localScopedLock (localResourcesLock);

    auto presetFile = findPresetFile (presetName);
    if (presetFile.getFullPathName().isNotEmpty() && presetFile.existsAsFile())
    {
        currentPresetName = presetName;
        currentPresetWasModified = false;

        juce::MemoryMappedFile file (presetFile, juce::MemoryMappedFile::readOnly);

        juce::ScopedValueSetter<bool> vs (presetLoadingInProgress, true);
        setStateInformation (file.getData(), int (file.getSize()));
        sendChangeMessage();
        return true;
    }

    return false;
}

void StateAndPresetManager::savePreset (const juce::String& presetName)
{
    juce::ScopedValueSetter<bool> vs (presetLoadingInProgress, true);

    currentPresetWasModified = false;
    storePreset (presetName, false);
    loadPreset (presetName);
}

void StateAndPresetManager::storePreset (const juce::String& presetName, bool skipIfPresetWithThisNameExists)
{
    juce::ScopedLock localScopedLock (localResourcesLock);

    if (currentPresetWasModified)
        return;

    currentPresetName = presetName;
    sendChangeMessage();

    juce::MemoryBlock newPresetFileContent;
    getStateInformation (newPresetFileContent);

    auto presetFile = findPresetFile (presetName);
    auto presetFileExisting = presetFile.getFullPathName().isNotEmpty();

    if (presetFileExisting && skipIfPresetWithThisNameExists)
        return;

    if (!presetFileExisting)
        presetFile = presetDirectory.getChildFile (presetName + "." + JB_PRESET_FILE_EXTENSION);

    auto creatingFile = presetFile.create();

    jassert (creatingFile.wasOk());
    if (creatingFile.failed())
        return;

    juce::FileOutputStream stream (presetFile);
    if (stream.openedOk())
    {
        stream.setPosition (0);
        stream.truncate();
        stream.write (newPresetFileContent.getData(), newPresetFileContent.getSize());
    }
    else
        return;

    if (!presetFileExisting)
    {
        juce::ScopedLock sharedScopedLock (sharedResourcesLock);
        presetFilesAvailable.add (std::move (presetFile));
        presetFilesAvailableChanged();
    }
}

const juce::File StateAndPresetManager::findPresetFile (const juce::String& presetNameToLookFor)
{
    auto presetFile = std::find_if (presets.begin(), presets.end(),
                                    [&presetNameToLookFor] (const NameFileMapping& p)
                                    {
                                        return p.first == presetNameToLookFor;
                                    });

    if (presetFile != presets.end())
        return presetFile->second;

    return {};
}


void StateAndPresetManager::presetFilesAvailableChanged()
{
    // note: never lock sharedResourcesLock inside here to avoid a deadlock, this function will be called with the
    // shared resources locked
    juce::ScopedLock scopedLock (localResourcesLock);

    presets.clear();

    for (auto& presetFile : presetFilesAvailable)
        presets.emplace_back (std::make_pair (presetFile.getFileNameWithoutExtension(), presetFile));

    sendChangeMessage();
}

juce::StringArray StateAndPresetManager::getPresetList()
{
    juce::ScopedLock scopedLock (localResourcesLock);

    juce::StringArray presetList;
    presetList.ensureStorageAllocated (int (presets.size()));

    for (auto& preset : presets)
        presetList.add (preset.first);

    return presetList;
}

juce::String StateAndPresetManager::getCurrentPresetName()
{
    juce::ScopedLock scopedLock (localResourcesLock);
    return currentPresetName;
}

void StateAndPresetManager::getStateInformation (juce::MemoryBlock& destData)
{
    parametersLock.enter();
    auto state = parameters.copyState();
    parametersLock.exit();

    state.setProperty (presetNameID, currentPresetWasModified ? "" : currentPresetName, nullptr);

    auto xml = state.createXml();
    processor.copyXmlToBinary (*xml, destData);
}

void StateAndPresetManager::setStateInformation (const void* data, int sizeInBytes)
{
    auto xmlState = processor.getXmlFromBinary (data, sizeInBytes);

    if (xmlState.get() != nullptr)
    {
        juce::ScopedLock scopedLock (parametersLock);

        if (xmlState->hasTagName (parameters.state.getType()))
        {
            parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
            juce::String presetNameLoaded = parameters.state.getProperty (presetNameID, "");

            if (presetNameLoaded.isNotEmpty())
                storePreset (presetNameLoaded, true);
        }
    }
}

void StateAndPresetManager::parameterChanged (const juce::String&, float)
{
    if (!presetLoadingInProgress)
        modifiedCurrentPreset();
}

void StateAndPresetManager::modifiedCurrentPreset ()
{
    if (currentPresetWasModified || currentPresetName.isEmpty())
        return;

    currentPresetWasModified = true;
    sendChangeMessage();
}

const File StateAndPresetManager::presetDirectory = File::getSpecialLocation (File::SpecialLocationType::userApplicationDataDirectory)
                                                    #if JUCE_MAC
                                                    .getChildFile ("Audio/Presets")
                                                    #endif
                                                    .getChildFile (JucePlugin_Manufacturer)
                                                    .getChildFile (JucePlugin_Name);

const juce::Identifier              StateAndPresetManager::presetNameID ("PresetName");
juce::Array<juce::File>             StateAndPresetManager::presetFilesAvailable;
juce::Array<StateAndPresetManager*> StateAndPresetManager::allManagers;
juce::CriticalSection               StateAndPresetManager::sharedResourcesLock;

}
