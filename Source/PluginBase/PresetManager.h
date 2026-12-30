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

#include <juce_audio_processors/juce_audio_processors.h>

namespace jb
{
class PresetManagerComponent;

class StateAndPresetManager : private juce::AudioProcessorValueTreeState::Listener
{
public:
    StateAndPresetManager (juce::AudioProcessor& processorToCotrol,
                           juce::AudioProcessorValueTreeState& apvts,
                           juce::StringArray&& managedParameters,
                           juce::UndoManager& undoManager);

    ~StateAndPresetManager() override;

    std::unique_ptr<PresetManagerComponent> createPresetManagerComponent (juce::Component& editor, bool withUndoRedoButtons);

    bool loadPreset (const juce::String& presetName);

    void storePreset (const juce::String& presetName, bool skipIfPresetWithThisNameExists = false);

    void getStateInformation (juce::MemoryBlock& destData);
    void setStateInformation (const void* data, int sizeInBytes);

    static const juce::File presetDirectory;
private:
    friend class PresetManagerComponent;

    template <class ParameterProvider>
    friend class PluginAudioProcessorBase;

    static const juce::Identifier presetNameID;

    static juce::Array<juce::File>             presetFilesAvailable;
    static juce::Array<StateAndPresetManager*> allManagers;
    static juce::CriticalSection               sharedResourcesLock;

    juce::AudioProcessor&               processor;
    juce::UndoManager&                  undoManager;
    juce::AudioProcessorValueTreeState& parameters;
    juce::CriticalSection               parametersLock;
    bool                                presetLoadingInProgress = false;

    using NameFileMapping = std::pair<juce::String, const juce::File>;
    std::vector<NameFileMapping> presets;
    juce::String                 currentPresetName;
    bool                         currentPresetWasModified = false;
    juce::CriticalSection        localResourcesLock;

    PresetManagerComponent* presetManagerComponent = nullptr;

    const juce::File findPresetFile (const juce::String& presetNameToLookFor);

    void presetFilesAvailableChanged();

    juce::StringArray getPresetList();

    void parameterChanged (const juce::String &parameterID, float /* newValue */) override;
    void modifiedCurrentPreset();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StateAndPresetManager)
};

class PresetManagerComponent : public juce::Component
{
public:
    ~PresetManagerComponent() override;

    using OnResizeFunction = std::function<void(const Component& presetManagerComponent)>;

    void paint (juce::Graphics& g) override;

    /** This lambda can be used to override the default layout of the sub-components */
    OnResizeFunction onResizeFunction = nullptr;

    juce::Component& getSaveButton() { return saveButton; }
    juce::Component& getPresetMenu() { return presetMenu; }

    juce::Component* getUndoButton() { return undoButton.get(); }
    juce::Component* getRedoButton() { return redoButton.get(); }

    const bool hasRedoUndoButtons;
private:

    struct SaveComponent : public juce::Component
    {
        SaveComponent (PresetManagerComponent* parent);

        void paint (juce::Graphics& g) override;

        void resized() override;

        SafePointer<PresetManagerComponent> presetManagerComponent;
        juce::TextEditor editor;
        juce::TextButton saveButton   { "Ok" };
        juce::TextButton cancelButton { "Cancel" };
    };

    friend class StateAndPresetManager;

    juce::Component&       editor;
    StateAndPresetManager& manager;

    juce::TextButton saveButton { "Save Preset" };
    juce::ComboBox   presetMenu;
    std::unique_ptr<juce::TextButton> undoButton, redoButton;

    SafePointer<SaveComponent> saveComponent;

    PresetManagerComponent (juce::Component& editorToOverlayWithSaveDialogue, StateAndPresetManager* managerToReferTo, bool withRedoUndoButtons);

    void resized() override;

    void presetsAvailableChanged();
    void modifiedCurrentPreset();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManagerComponent)
};

}
