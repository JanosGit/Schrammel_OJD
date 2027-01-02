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
#include "PluginAudioProcessorBase.h"

namespace jb
{

/** Base class for a plugin editor with some useful basic things ready.

    - It is designed with resizable plugin editors in mind. If IsResizable::Yes is passed to the constructor it will set up
      a connection to your processor's value tree to (re)store the size and will make the editor resizable by a bottom
      right resizer component.
    - It inherits juce::ComponentBoundsConstrainer and applies itself as the constrainer to the editor if desired. For
      custom constraints, you can e.g. override checkBounds and can expect that all resize operations are constrained by
      it.
 */
template <int defaultWidth, int defaultHeight>
class PluginEditorBase : public juce::AudioProcessorEditor,
                         public juce::ComponentBoundsConstrainer,
                         private juce::Value::Listener
{
public:
    enum class IsResizable : bool
    {
        Yes = true,
        No = false
    };

    enum class UseConstrainer : bool
    {
        Yes = true,
        No = false
    };

    template <class ParameterProvider>
    PluginEditorBase (PluginAudioProcessorBase<ParameterProvider>& proc,
                      IsResizable isResizable,
                      UseConstrainer useConstrainer)
        : juce::AudioProcessorEditor (proc)
    {
        if (useConstrainer == UseConstrainer::Yes)
        {
            // Using a constrainer for a non-resizable plugin makes no sense
            jassert (isResizable == IsResizable::Yes);
        }

        if (isResizable == IsResizable::Yes)
        {
            setResizable (true, true);

            if (useConstrainer == UseConstrainer::Yes)
                setConstrainer (this);

            // Make the UI size restorable
            auto uiStateTree = proc.parameters.state.getChildWithName (uiStateTreeType);

            // If you hit this assert, you probably forgot to add this subtree to your parameters. To do so call
            // parameters.state.appendChild (*YourPluginEditor*::createUIStateSubtree(), nullptr);
            // in your plugin processors constructor
            jassert (uiStateTree.isValid());

            lastUIWidth.referTo (uiStateTree.getPropertyAsValue (uiStateTreeWidth, nullptr));
            lastUIHeight.referTo (uiStateTree.getPropertyAsValue (uiStateTreeHeight, nullptr));
            lastUIWidth.addListener (this);
            lastUIHeight.addListener (this);
        }
    }

    /** Call this as the last thing in your editor's constructor to restore its size.

        The size is taken from the value tree. If this is a fresh instance, the default size is applied.
     */
    void restoreSizeFromState()
    {
        setSize (lastUIWidth.getValue(), lastUIHeight.getValue());
    }

    /** If you chose to use a non-resizable editor call this to apply the default size instead. */
    void setDefaultSize()
    {
        setSize (defaultWidth, defaultHeight);
    }

    /** Override this to handle your resizing work just as you'd do in the normal resized callback.

        You can be sure that the new size matches all constraints you imposed and that the new size will be stored so
        that re-opening the editor will restore the last size.
     */
    virtual void constrainedResized() = 0;

    /** To be called by the processor to add a subtree to the plugin state that contains GUI-related information. */
    static const juce::ValueTree createUIStateSubtree()
    {
        return juce::ValueTree (uiStateTreeType,
                                { { uiStateTreeWidth, defaultWidth },
                                  { uiStateTreeHeight, defaultHeight } });
    }

private:
    void resized() override
    {
        checkComponentBounds (this);

        constrainedResized();

        // Store size
        lastUIHeight = getHeight();
        lastUIWidth = getWidth();
    }

    void valueChanged (juce::Value&) override
    {
        setSize (lastUIWidth.getValue(), lastUIHeight.getValue());
    }

    static const juce::Identifier uiStateTreeType, uiStateTreeWidth, uiStateTreeHeight;

    juce::Value lastUIWidth, lastUIHeight;
};

template <int w, int h>
const juce::Identifier PluginEditorBase<w, h>::uiStateTreeType ("uiState");
template <int w, int h>
const juce::Identifier PluginEditorBase<w, h>::uiStateTreeWidth ("width");
template <int w, int h>
const juce::Identifier PluginEditorBase<w, h>::uiStateTreeHeight ("height");
} // namespace jb
