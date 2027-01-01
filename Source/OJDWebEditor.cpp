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

#include "OJDWebEditor.h"
#include "OJDMessageOfTheDay.h"
#include "PluginBase/GitVersion.h"
#include <WebUIData.h>

//==============================================================================
static juce::WebBrowserComponent::Options::WinWebView2 getWebView2Options()
{
    // WebView2 needs a writable folder for its cache. The default is next to the executable, which is the DAW's
    // installation folder and usually isn't writable.
    auto userDataFolder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Schrammel OJD WebView2");

    return juce::WebBrowserComponent::Options::WinWebView2()
        .withUserDataFolder (userDataFolder)
        .withBackgroundColour (juce::Colours::white);
}

static juce::RangedAudioParameter& getParameter (OJDAudioProcessor& proc, const juce::String& id)
{
    auto* parameter = proc.parameters.getParameter (id);
    jassert (parameter != nullptr);
    return *parameter;
}

//==============================================================================
OJDWebEditor::OJDWebEditor (OJDAudioProcessor& proc)
  : jb::PluginEditorBase<WebUILayout::minWidth, WebUILayout::minHeight> (proc, IsResizable::Yes, UseConstrainer::Yes),
    ojdProcessor (proc),
    webView (juce::WebBrowserComponent::Options()
                 .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
                 .withWinWebView2Options (getWebView2Options())
                 .withNativeIntegrationEnabled()
                 .withOptionsFrom (driveRelay)
                 .withOptionsFrom (toneRelay)
                 .withOptionsFrom (volumeRelay)
                 .withOptionsFrom (hpLpRelay)
                 .withOptionsFrom (bypassRelay)
                 .withOptionsFrom (controlParameterIndexReceiver)
                 .withInitialisationData ("pluginInfo", getPluginInfo())
                 .withNativeFunction ("getMessageOfTheDay", [this] (const auto&, auto completion) { requestMessageOfTheDay (std::move (completion)); })
                 .withEventListener ("resizeStarted", [this] (const auto&) { webViewBoundsAtResizeStart = webView.getLocalBounds(); })
                 .withEventListener ("resizeDragged", [this] (const auto& details) { resizeFromCorner (details); })
                 .withEventListener ("presetBarReady", [this] (const auto&) { sendPresetBarState(); })
                 .withEventListener ("loadPreset", [this] (const auto& details) { ojdProcessor.stateAndPresetManager.loadPreset (details["name"].toString()); })
                 .withNativeFunction ("savePreset", [this] (const auto& args, auto completion) { savePreset (args, std::move (completion)); })
                 .withEventListener ("undo", [this] (const auto&) { ojdProcessor.undoManager.undo(); })
                 .withEventListener ("redo", [this] (const auto&) { ojdProcessor.undoManager.redo(); })
                 .withResourceProvider ([] (const auto& url) { return getResource (url); })),
    driveAttachment  (getParameter (proc, OJDParameters::Sliders::Drive::id),    driveRelay,  &proc.undoManager),
    toneAttachment   (getParameter (proc, OJDParameters::Sliders::Tone::id),     toneRelay,   &proc.undoManager),
    volumeAttachment (getParameter (proc, OJDParameters::Sliders::Volume::id),   volumeRelay, &proc.undoManager),
    hpLpAttachment   (getParameter (proc, OJDParameters::Switches::HpLp::id),    hpLpRelay,   &proc.undoManager),
    bypassAttachment (getParameter (proc, OJDParameters::Switches::Bypass::id),  bypassRelay, &proc.undoManager)
{
    proc.stateAndPresetManager.addChangeListener (this);
    proc.undoManager.addChangeListener (this);

    // The web view is a native view, which would cover JUCE's resize corner. The page has its own, see ResizeCorner.ts.
    setResizable (true, false);

    addAndMakeVisible (webView);
    webView.goToURL (getWebUIRoot());

    restoreSizeFromState();
}

OJDWebEditor::~OJDWebEditor()
{
    ojdProcessor.undoManager.removeChangeListener (this);
    ojdProcessor.stateAndPresetManager.removeChangeListener (this);
}

void OJDWebEditor::constrainedResized()
{
    webView.setBounds (getLocalBounds());
}

void OJDWebEditor::checkBounds (juce::Rectangle<int>& bounds, const juce::Rectangle<int>&, const juce::Rectangle<int>&, bool, bool, bool, bool)
{
    auto height        = juce::jmax (WebUILayout::minHeight, bounds.getHeight());
    auto contentHeight = height - WebUILayout::presetBarHeight;

    bounds.setSize (WebUILayout::getWidthForContentHeight (contentHeight), height);
}

void OJDWebEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::white);
}

int OJDWebEditor::getControlParameterIndex (juce::Component&)
{
    // The web view is a single component, so it can't tell the host which control is under the mouse. The web
    // page reports that itself, through the data-parameter-index attributes of its controls.
    return controlParameterIndexReceiver.getControlParameterIndex();
}

void OJDWebEditor::setControlHighlight (ParameterControlHighlightInfo info)
{
    // Pro Tools asks to highlight a control, e.g. when its automation is shown. The page draws the highlight.
    auto* details = new juce::DynamicObject();
    details->setProperty ("parameterIndex", info.parameterIndex);
    details->setProperty ("isHighlighted",  info.isHighlighted);
    details->setProperty ("colour",         "#" + info.suggestedColour.toDisplayString (false));

    webView.emitEventIfBrowserIsVisible ("controlHighlight", juce::var (details));
}

//==============================================================================
juce::String OJDWebEditor::getWebUIRoot()
{
   #ifdef OJD_WEB_UI_DEV_SERVER_URL
    return OJD_WEB_UI_DEV_SERVER_URL;
   #else
    return juce::WebBrowserComponent::getResourceProviderRoot();
   #endif
}

juce::var OJDWebEditor::getPluginInfo()
{
    auto* info = new juce::DynamicObject();
    info->setProperty ("version",   JucePlugin_VersionString);
    info->setProperty ("commit",    juce::String (ProjectInfo::Git::commit));
    info->setProperty ("branch",    juce::String (ProjectInfo::Git::branch));
    info->setProperty ("buildDate", juce::Time::getCompilationDate().toString (true, true, false));
    return juce::var (info);
}

void OJDWebEditor::requestMessageOfTheDay (juce::WebBrowserComponent::NativeFunctionCompletion completion)
{
    messageCompletion = std::move (completion);
    numMessagePollsLeft = 10;
    messageTimer.startTimer (100);
}

void OJDWebEditor::pollMessageOfTheDay()
{
    juce::var result;

    if (auto message = getMessageToShow (ojdProcessor, 0))
    {
        auto* details = new juce::DynamicObject();
        details->setProperty ("text", message->text);
        details->setProperty ("link", message->link.toString (true));
        result = juce::var (details);
    }
    else if (--numMessagePollsLeft > 0)
    {
        return;
    }

    // Without a message, the page gets an undefined result
    messageTimer.stopTimer();
    messageCompletion (result);
}

void OJDWebEditor::resizeFromCorner (const juce::var& details)
{
    auto width  = static_cast<double> (details["width"])  * webViewBoundsAtResizeStart.getWidth();
    auto height = static_cast<double> (details["height"]) * webViewBoundsAtResizeStart.getHeight();

    // This applies the limits in checkBounds
    setBoundsConstrained (getBounds().withSize (juce::roundToInt (width), juce::roundToInt (height)));
}

void OJDWebEditor::savePreset (const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion completion)
{
    const auto result = ojdProcessor.stateAndPresetManager.savePreset (args[0].toString());
    completion (result.getErrorMessage());
}

void OJDWebEditor::sendPresetBarState()
{
    auto& presetManager = ojdProcessor.stateAndPresetManager;

    auto* state = new juce::DynamicObject();
    state->setProperty ("presets",       presetManager.getPresetList());
    state->setProperty ("currentPreset", presetManager.getCurrentPresetName());
    state->setProperty ("isModified",    presetManager.isCurrentPresetModified());
    state->setProperty ("canUndo",       ojdProcessor.undoManager.canUndo());
    state->setProperty ("canRedo",       ojdProcessor.undoManager.canRedo());

    webView.emitEventIfBrowserIsVisible ("presetBarState", juce::var (state));
}

bool OJDWebEditor::SinglePageBrowser::pageAboutToLoad (const juce::String& newURL)
{
    if (newURL.startsWith (getWebUIRoot()) || newURL.startsWith ("about:"))
        return true;

    if (newURL.startsWith ("https://") || newURL.startsWith ("http://"))
        juce::URL (newURL).launchInDefaultBrowser();

    return false;
}

static const char* getMimeTypeForFile (const juce::String& filename)
{
    static const std::map<juce::String, const char*> mimeTypes =
    {
        { "html", "text/html" },
        { "js",   "text/javascript" },
        { "css",  "text/css" },
        { "svg",  "image/svg+xml" },
        { "png",  "image/png" },
        { "json", "application/json" },
        { "woff2", "font/woff2" },
        { "ttf",  "font/ttf" }
    };

    auto it = mimeTypes.find (filename.fromLastOccurrenceOf (".", false, false).toLowerCase());

    // If you hit this, add the missing file type to the map above
    jassert (it != mimeTypes.end());
    return it != mimeTypes.end() ? it->second : "application/octet-stream";
}

std::optional<juce::WebBrowserComponent::Resource> OJDWebEditor::getResource (const juce::String& url)
{
    // url is the path part of the address the page asked for, e.g. "/" or "/assets/index.js"
    auto path = url.upToFirstOccurrenceOf ("?", false, false).trimCharactersAtStart ("/");

    if (path.isEmpty())
        path = "index.html";

    // Binary data keeps only file names, not folders. The names in the web UI build output are unique, see
    // WebUI/vite.config.ts.
    auto filename = path.fromLastOccurrenceOf ("/", false, false);

    for (int i = 0; i < WebUIData::namedResourceListSize; ++i)
    {
        if (filename != WebUIData::originalFilenames[i])
            continue;

        int size = 0;
        auto* data = WebUIData::getNamedResource (WebUIData::namedResourceList[i], size);

        std::vector<std::byte> bytes (static_cast<size_t> (size));
        std::memcpy (bytes.data(), data, bytes.size());

        return juce::WebBrowserComponent::Resource { std::move (bytes), getMimeTypeForFile (filename) };
    }

    return std::nullopt;
}
