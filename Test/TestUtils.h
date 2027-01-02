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

#include <cmath>
#include <complex>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

namespace TestUtils
{

/** Creates a buffer with the values offset + 1, offset + 2, ..., so that each sample can be identified. */
inline juce::AudioBuffer<float> makeRamp (int numChannels, int numSamples, int offset = 0)
{
    juce::AudioBuffer<float> buffer (numChannels, numSamples);

    for (int c = 0; c < numChannels; ++c)
        for (int s = 0; s < numSamples; ++s)
            buffer.setSample (c, s, static_cast<float> (offset + s + 1));

    return buffer;
}

inline juce::AudioBuffer<float> makeConstant (int numChannels, int numSamples, float value)
{
    juce::AudioBuffer<float> buffer (numChannels, numSamples);

    for (int c = 0; c < numChannels; ++c)
        juce::FloatVectorOperations::fill (buffer.getWritePointer (c), value, numSamples);

    return buffer;
}

inline juce::AudioBuffer<float> makeImpulse (int numChannels, int numSamples, float value = 1.0f)
{
    auto buffer = makeConstant (numChannels, numSamples, 0.0f);

    for (int c = 0; c < numChannels; ++c)
        buffer.setSample (c, 0, value);

    return buffer;
}

inline juce::AudioBuffer<float> makeSine (int numChannels, int numSamples, double frequency, double sampleRate, float amplitude)
{
    juce::AudioBuffer<float> buffer (numChannels, numSamples);

    for (int c = 0; c < numChannels; ++c)
        for (int s = 0; s < numSamples; ++s)
            buffer.setSample (c, s, amplitude * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * frequency * s / sampleRate)));

    return buffer;
}

/** Processes the buffer in place, split into blocks of blockSize samples. */
inline void process (juce::dsp::ProcessorBase& processor, juce::AudioBuffer<float>& buffer, int blockSize)
{
    juce::dsp::AudioBlock<float> wholeBuffer (buffer);

    for (int start = 0; start < buffer.getNumSamples(); start += blockSize)
    {
        const auto length = std::min (blockSize, buffer.getNumSamples() - start);
        auto block = wholeBuffer.getSubBlock (static_cast<size_t> (start), static_cast<size_t> (length));
        processor.process (juce::dsp::ProcessContextReplacing<float> (block));
    }
}

/** Processes the buffer in place, split into blocks of blockSize samples. */
inline void process (juce::AudioProcessor& processor, juce::AudioBuffer<float>& buffer, int blockSize)
{
    juce::MidiBuffer midi;

    for (int start = 0; start < buffer.getNumSamples(); start += blockSize)
    {
        const auto length = std::min (blockSize, buffer.getNumSamples() - start);
        juce::AudioBuffer<float> block (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), start, length);
        processor.processBlock (block, midi);
    }
}

inline std::vector<float> toVector (const juce::AudioBuffer<float>& buffer, int channel = 0)
{
    const auto* samples = buffer.getReadPointer (channel);
    return { samples, samples + buffer.getNumSamples() };
}

/** Evaluates the frequency response of an impulse response at a single frequency. */
inline std::complex<double> frequencyResponse (const juce::AudioBuffer<float>& impulseResponse, double frequency, double sampleRate)
{
    std::complex<double> sum;

    for (int s = 0; s < impulseResponse.getNumSamples(); ++s)
        sum += static_cast<double> (impulseResponse.getSample (0, s)) * std::polar (1.0, -juce::MathConstants<double>::twoPi * frequency * s / sampleRate);

    return sum;
}

inline bool allSamplesAreFinite (const juce::AudioBuffer<float>& buffer)
{
    for (int c = 0; c < buffer.getNumChannels(); ++c)
        for (int s = 0; s < buffer.getNumSamples(); ++s)
            if (! std::isfinite (buffer.getSample (c, s)))
                return false;

    return true;
}

} // namespace TestUtils
