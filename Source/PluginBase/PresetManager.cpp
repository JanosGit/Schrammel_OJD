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
        juce::MemoryMappedFile file (presetFile, juce::MemoryMappedFile::readOnly);

        juce::ScopedValueSetter<bool> vs (presetLoadingInProgress, true);
        setStateInformation (file.getData(), int (file.getSize()));

        // The file also contains the name it was saved with, which is a different one if the user has renamed the file
        currentPresetName = presetName;
        currentPresetWasModified = false;
        sendChangeMessage();
        return true;
    }

    return false;
}

/** The characters that are not allowed in preset names, as these are used as file names.

    A slash would put the file into a subfolder, where it isn't found again. The other characters are only forbidden on
    Windows, but are rejected everywhere so that presets can be shared between platforms.
 */
static const juce::String forbiddenCharacters = "/\\:*?\"<>|";

juce::Result StateAndPresetManager::savePreset (const juce::String& presetName)
{
    juce::ScopedLock localScopedLock (localResourcesLock);

    // Presets that already exist can always be replaced, their names obviously work on this system
    if (findPresetFile (presetName) == File())
    {
        juce::StringArray charactersFound;

        for (auto character : forbiddenCharacters)
            if (presetName.containsChar (character))
                charactersFound.add (juce::String::charToString (character));

        if (!charactersFound.isEmpty())
            return juce::Result::fail ("A preset name can't contain " + charactersFound.joinIntoString (" "));
    }

    juce::ScopedValueSetter<bool> vs (presetLoadingInProgress, true);

    const auto previousPresetName  = currentPresetName;
    const bool previousWasModified = currentPresetWasModified;

    currentPresetWasModified = false;
    const auto result = storePreset (presetName);

    if (result.failed())
    {
        currentPresetName        = previousPresetName;
        currentPresetWasModified = previousWasModified;
        return result;
    }

    loadPreset (presetName);
    return result;
}

juce::Result StateAndPresetManager::storePreset (const juce::String& presetName)
{
    juce::ScopedLock localScopedLock (localResourcesLock);

    currentPresetName = presetName;
    sendChangeMessage();

    juce::MemoryBlock newPresetFileContent;
    getStateInformation (newPresetFileContent);

    auto presetFile = findPresetFile (presetName);
    auto presetFileExisting = presetFile.getFullPathName().isNotEmpty();

    if (!presetFileExisting)
        presetFile = presetDirectory.getChildFile (presetName + "." + JB_PRESET_FILE_EXTENSION);

    const auto couldNotWriteFile = juce::Result::fail ("The preset file couldn't be written");

    if (presetFile.create().failed())
        return couldNotWriteFile;

    juce::FileOutputStream stream (presetFile);
    if (!stream.openedOk())
        return couldNotWriteFile;

    stream.setPosition (0);
    stream.truncate();
    stream.write (newPresetFileContent.getData(), newPresetFileContent.getSize());
    stream.flush();

    if (stream.getStatus().failed())
        return couldNotWriteFile;

    if (!presetFileExisting)
    {
        juce::ScopedLock sharedScopedLock (sharedResourcesLock);
        presetFilesAvailable.add (std::move (presetFile));
        presetFilesAvailableChanged();
    }

    return juce::Result::ok();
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

    state.setProperty (presetNameID, currentPresetWasModified ? juce::String() : getCurrentPresetName(), nullptr);

    auto xml = state.createXml();
    processor.copyXmlToBinary (*xml, destData);
}

void StateAndPresetManager::setStateInformation (const void* data, int sizeInBytes)
{
    auto xmlState = processor.getXmlFromBinary (data, sizeInBytes);

    if (xmlState == nullptr || !xmlState->hasTagName (parameters.state.getType()))
        return;

    juce::String presetNameLoaded;

    {
        juce::ScopedLock scopedLock (parametersLock);
        parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
        presetNameLoaded = parameters.state.getProperty (presetNameID, "");
    }

    if (presetNameLoaded.isEmpty())
        return;

    // Only the name is restored. The preset file might not exist, e.g. because the user has deleted it or the session comes
    // from another computer. Don't create it here, presets are only written when the user saves them.
    {
        juce::ScopedLock scopedLock (localResourcesLock);
        currentPresetName = presetNameLoaded;
        currentPresetWasModified = false;
    }

    sendChangeMessage();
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
