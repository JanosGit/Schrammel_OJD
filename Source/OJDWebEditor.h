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

#include <juce_gui_extra/juce_gui_extra.h>
#include "OJDProcessor.h"
#include "OJDLookAndFeel.h"
#include "PluginBase/PluginEditorBase.h"
#include "PluginBase/PresetManager.h"

/** Some constants derived from the GUI design */
struct OJDEditorConstants
{
    static constexpr int   presetManagerComponentHeight = 20;
    static constexpr int   contentMinHeight             = 568;
    static constexpr int   overallMinHeight             = presetManagerComponentHeight + contentMinHeight;
    static constexpr int   contentMinWidth              = 310;
    static constexpr float contentAspectRatio           = 0.5876168224f;
};

/**
 * The editor with a web view based UI. The pedal is an HTML page (see the WebUI folder) shown in a
 * juce::WebBrowserComponent, the preset bar above it is still a native JUCE component.
 *
 * Each parameter has a relay, which is the C++ end of a connection to a control object in the web page with the
 * same name, and a parameter attachment, which connects the relay to the parameter, like a SliderAttachment
 * connects a juce::Slider.
 */
class OJDWebEditor : public jb::PluginEditorBase<OJDEditorConstants::contentMinWidth, OJDEditorConstants::overallMinHeight>,
                     public OJDEditorConstants
{
public:
    explicit OJDWebEditor (OJDAudioProcessor&);
    ~OJDWebEditor() override;

    void constrainedResized() override;
    void checkBounds (juce::Rectangle<int>& bounds, const juce::Rectangle<int>&, const juce::Rectangle<int>&, bool, bool, bool, bool) override;
    void paint (juce::Graphics& g) override;

    int  getControlParameterIndex (juce::Component&) override;
    void setControlHighlight (ParameterControlHighlightInfo info) override;

private:
    /** Serves the files of the web UI, which are embedded as binary data, to the web view */
    static std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);

    /** Only allows the web view to show the web UI itself, links are opened in the default browser instead */
    struct SinglePageBrowser : juce::WebBrowserComponent
    {
        using juce::WebBrowserComponent::WebBrowserComponent;
        bool pageAboutToLoad (const juce::String& newURL) override;
    };

    static juce::String getWebUIRoot();

    /** The version info shown on the settings page */
    static juce::var getPluginInfo();

    /**
     * The native function 'getMessageOfTheDay'. The page calls it once it's ready to show a message. Calling the
     * completion resolves the Promise the page is waiting for.
     */
    void requestMessageOfTheDay (juce::WebBrowserComponent::NativeFunctionCompletion completion);
    void pollMessageOfTheDay();

    /** Called while the resize corner in the page is dragged, with the new size as a factor of the size at the start */
    void resizeFromCorner (const juce::var& details);

    OJDAudioProcessor& ojdProcessor;

    /** The size of the web view when the user started to drag the resize corner */
    juce::Rectangle<int> webViewBoundsAtResizeStart;

    // The server might not have answered yet when the page asks for the message, so poll for a moment
    juce::TimedCallback messageTimer { [this] { pollMessageOfTheDay(); } };
    juce::WebBrowserComponent::NativeFunctionCompletion messageCompletion;
    int numMessagePollsLeft = 0;

    // The relays have to be declared before the web view: it keeps references to them, so they must be created
    // before and destroyed after it. Members are destroyed in reverse order of declaration.
    juce::WebSliderRelay       driveRelay  { "drive" };
    juce::WebSliderRelay       toneRelay   { "tone" };
    juce::WebSliderRelay       volumeRelay { "volume" };
    juce::WebToggleButtonRelay hpLpRelay   { "hpLp" };
    juce::WebToggleButtonRelay bypassRelay { "bypass" };

    /** Receives the parameter under the mouse from the web page, for Pro Tools' automation shortcuts */
    juce::WebControlParameterIndexReceiver controlParameterIndexReceiver;

    SinglePageBrowser webView;

    juce::WebSliderParameterAttachment       driveAttachment, toneAttachment, volumeAttachment;
    juce::WebToggleButtonParameterAttachment hpLpAttachment, bypassAttachment;

    OJDLookAndFeel ojdLookAndFeel;

    std::unique_ptr<jb::PresetManagerComponent> presetManagerComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OJDWebEditor)
};
