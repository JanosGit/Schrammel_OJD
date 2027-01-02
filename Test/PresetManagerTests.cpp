/*

This file is part of the Schrammel OJD audio plugin.
Copyright (C) 2027  Janos Buttgereit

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

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "OJDProcessor.h"

using Catch::Matchers::WithinAbs;

static void deletePresetFiles()
{
    for (const auto& file : jb::StateAndPresetManager::presetDirectory.findChildFiles (juce::File::findFiles, false, "*.xml"))
        file.deleteFile();
}

/** Deletes all preset files when it's created, unless the preset folder is the one of an installed OJD. */
struct PresetFileCleaner
{
    PresetFileCleaner()
    {
        // Stop here if the preset folder is the real one, e.g. because the definition in Test/CMakeLists.txt was
        // changed
        const auto realPresetsRoot = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
        REQUIRE_FALSE (jb::StateAndPresetManager::presetDirectory.isAChildOf (realPresetsRoot));

        deletePresetFiles();
    }
};

/** Starts each test without any presets.

    This deletes files, but never the presets of an installed OJD: Test/CMakeLists.txt sets JucePlugin_Manufacturer to a
    path in the build folder, so the tests have their own preset folder there.
 */
class TestPresets
{
public:
    ~TestPresets()
    {
        // Wait for the server request the constructor of the processor has started, see TestOJD
        processor.getMessageOfTheDay (60000);
        deletePresetFiles();
    }

    juce::RangedAudioParameter& drive() { return *processor.parameters.getParameter (OJDParameters::Sliders::Drive::id); }

    /** The processor looks for presets when it's created, so this has to be declared before it. */
    PresetFileCleaner fileCleaner;

    OJDAudioProcessor processor;
    jb::StateAndPresetManager& presets = processor.stateAndPresetManager;
};

TEST_CASE ("There is no current preset at first", "[Presets]")
{
    TestPresets test;

    CHECK (test.presets.getPresetList().isEmpty());
    CHECK (test.presets.getCurrentPresetName().isEmpty());

    test.drive().setValueNotifyingHost (0.1f);
    CHECK_FALSE (test.presets.isCurrentPresetModified());
}

TEST_CASE ("Changing a parameter marks the current preset as modified", "[Presets]")
{
    TestPresets test;
    REQUIRE (test.presets.savePreset ("A"));

    CHECK (test.presets.getPresetList() == juce::StringArray ("A"));
    CHECK (test.presets.getCurrentPresetName() == "A");
    CHECK_FALSE (test.presets.isCurrentPresetModified());

    test.drive().setValueNotifyingHost (0.1f);

    CHECK (test.presets.getCurrentPresetName() == "A");
    CHECK (test.presets.isCurrentPresetModified());
}

TEST_CASE ("Loading a preset restores the parameters", "[Presets]")
{
    TestPresets test;

    test.drive().setValueNotifyingHost (0.25f);
    REQUIRE (test.presets.savePreset ("A"));
    test.drive().setValueNotifyingHost (0.75f);
    REQUIRE (test.presets.savePreset ("B"));

    REQUIRE (test.presets.loadPreset ("A"));
    CHECK_THAT (test.drive().getValue(), WithinAbs (0.25f, 1e-3f));
    CHECK (test.presets.getCurrentPresetName() == "A");
    CHECK_FALSE (test.presets.isCurrentPresetModified());

    // Loading the current preset again discards the modifications
    test.drive().setValueNotifyingHost (0.5f);
    REQUIRE (test.presets.loadPreset ("A"));
    CHECK_THAT (test.drive().getValue(), WithinAbs (0.25f, 1e-3f));
    CHECK_FALSE (test.presets.isCurrentPresetModified());

    CHECK_FALSE (test.presets.loadPreset ("Does not exist"));
    CHECK (test.presets.getCurrentPresetName() == "A");
}

TEST_CASE ("Saving a modified preset under its own name replaces it", "[Presets]")
{
    TestPresets test;

    test.drive().setValueNotifyingHost (0.25f);
    REQUIRE (test.presets.savePreset ("A"));
    test.drive().setValueNotifyingHost (0.75f);
    REQUIRE (test.presets.savePreset ("A"));

    CHECK (test.presets.getPresetList() == juce::StringArray ("A"));
    CHECK_FALSE (test.presets.isCurrentPresetModified());

    test.drive().setValueNotifyingHost (0.5f);
    REQUIRE (test.presets.loadPreset ("A"));
    CHECK_THAT (test.drive().getValue(), WithinAbs (0.75f, 1e-3f));
}

TEST_CASE ("Forbidden characters in a preset name are rejected", "[Presets]")
{
    TestPresets test;

    REQUIRE (test.presets.savePreset ("A"));
    test.drive().setValueNotifyingHost (0.1f);

    for (const auto* name : { "Crunch/Lead", "Crunch\\Lead", "a:b", "a*b", "a?b", "a\"b", "a<b", "a>b", "a|b" })
    {
        CAPTURE (name);
        CHECK (test.presets.savePreset (name).failed());
    }

    CHECK (test.presets.savePreset ("Crunch/Lead?").getErrorMessage() == "A preset name can't contain / ?");

    // Nothing has changed
    CHECK (test.presets.getPresetList() == juce::StringArray ("A"));
    CHECK (test.presets.getCurrentPresetName() == "A");
    CHECK (test.presets.isCurrentPresetModified());
}

static juce::File getPresetFile (const juce::String& name)
{
    return jb::StateAndPresetManager::presetDirectory.getChildFile (name + ".xml");
}

TEST_CASE ("Restoring a session doesn't create a deleted preset again", "[Presets]")
{
    juce::MemoryBlock session;

    {
        TestPresets test;
        test.drive().setValueNotifyingHost (0.25f);
        REQUIRE (test.presets.savePreset ("A"));
        test.presets.getStateInformation (session);
    }

    // The preset file was deleted by the destructor of TestPresets
    TestPresets test;
    test.presets.setStateInformation (session.getData(), static_cast<int> (session.getSize()));

    CHECK_FALSE (getPresetFile ("A").exists());
    CHECK (test.presets.getPresetList().isEmpty());

    // Parameters and name are still restored
    CHECK_THAT (test.drive().getValue(), WithinAbs (0.25f, 1e-3f));
    CHECK (test.presets.getCurrentPresetName() == "A");
    CHECK_FALSE (test.presets.isCurrentPresetModified());
}

TEST_CASE ("Restoring a session replaces the current preset", "[Presets]")
{
    TestPresets test;
    juce::MemoryBlock session;

    test.drive().setValueNotifyingHost (0.25f);
    REQUIRE (test.presets.savePreset ("A"));
    test.presets.getStateInformation (session);

    test.drive().setValueNotifyingHost (0.75f);
    REQUIRE (test.presets.savePreset ("B"));
    test.drive().setValueNotifyingHost (0.5f);

    test.presets.setStateInformation (session.getData(), static_cast<int> (session.getSize()));

    CHECK_THAT (test.drive().getValue(), WithinAbs (0.25f, 1e-3f));
    CHECK (test.presets.getCurrentPresetName() == "A");
    CHECK_FALSE (test.presets.isCurrentPresetModified());
}

TEST_CASE ("A renamed preset file is loaded under its new name", "[Presets]")
{
    TestPresets test;
    REQUIRE (test.presets.savePreset ("Old"));
    REQUIRE (getPresetFile ("Old").moveFileTo (getPresetFile ("New")));

    // Presets are searched for when a plugin instance is created
    OJDAudioProcessor newInstance;
    auto& presets = newInstance.stateAndPresetManager;

    CHECK (presets.loadPreset ("New"));
    CHECK (presets.getCurrentPresetName() == "New");
    CHECK (presets.getPresetList() == juce::StringArray ("New"));
    CHECK_FALSE (getPresetFile ("Old").exists());

    newInstance.getMessageOfTheDay (60000);
}
