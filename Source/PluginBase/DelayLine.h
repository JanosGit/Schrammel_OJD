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

#include <juce_dsp/juce_dsp.h>

namespace jb
{

/**
 * A simple delay line implementation, designed primarily for the delayed bypass for plugins that introduce latency
 */
template<typename SampleType>
class MultichannelDelayLine
{
public:
    explicit MultichannelDelayLine (int numSamples, int nChannels = 1)
      : memory      (nChannels, numSamples),
        indices     (size_t (nChannels), 0),
        memoryPtr   (memory.getArrayOfWritePointers()),
        length      (numSamples),
        numChannels (nChannels)
    {
        memory.clear ();
    }

    /** Pushes a new sample into the delay line. This will overwrite the oldest sample */
    void push (SampleType valueToPush, int channel) noexcept
    {
        const auto c = static_cast<size_t> (channel);

        auto& idx = indices[c];
        memoryPtr[c][idx] = valueToPush;
        --idx;
        if (idx < 0) idx = 0;
    }

    /** Returns the oldest sample in the delay line */
    SampleType back (int channel) const noexcept
    {
        const auto c = static_cast<size_t> (channel);

        return memoryPtr[c][indices[c]];
    }

    /**
     * Reads the src buffer and writes the delayed signal into the dest buffer. Both buffers must not point to the
     * same memory.
     */
    void processBuffer (const SampleType* src, SampleType* dest, int bufferLength, int channel)
    {
        jassert (src != dest);

        for (int sample = 0; sample < bufferLength; ++sample)
        {
            dest[sample] = back (channel);
            push (src[sample], channel);
        }
    }

    /**
     * Reads the source block and writes the delayed signal into the destination block. The block must have the number
     * of channels and must not point to the same memory
     */
    void processBlock (const juce::dsp::AudioBlock<SampleType>& srcBlock, juce::dsp::AudioBlock<SampleType>& destBlock)
    {
        jassert (numChannels == static_cast<int> (srcBlock.getNumChannels()));
        jassert (numChannels == static_cast<int> (destBlock.getNumChannels()));
        jassert (srcBlock.getNumSamples() == destBlock.getNumSamples());

        auto numSamples = static_cast<int> (srcBlock.getNumSamples ());

        for (uint16_t channel = 0; channel < numChannels; ++channel)
            processBuffer (srcBlock.getChannelPointer (channel), destBlock.getChannelPointer (channel), numSamples, channel);
    }

    /** Clears the delay lines history */
    void reset()
    {
        std::fill (indices.begin(), indices.end(), 0);
        memory.clear();
    }

private:
    juce::AudioBuffer<SampleType> memory;
    std::vector<int> indices;

    SampleType* const* memoryPtr;
    const int length;
    const int numChannels;
};

}
