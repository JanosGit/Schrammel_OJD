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

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <jb_plugin_base/jb_plugin_base.h>
#include "TestUtils.h"

using DelayLine = jb::MultichannelDelayLine<float>;

/** The first numSamples samples of the ramp 1, 2, 3, ... delayed by the given delay */
static std::vector<float> makeDelayedRamp (int numSamples, int delay)
{
    std::vector<float> expected;

    for (int s = 0; s < numSamples; ++s)
        expected.push_back (s < delay ? 0.0f : static_cast<float> (s - delay + 1));

    return expected;
}

// Known bug: the index is stuck at 0, so the delay is always one sample
TEST_CASE ("Delay line delays by its length", "[DelayLine][known-bug]")
{
    const auto length = GENERATE (1, 2, 4, 5, 64);
    CAPTURE (length);

    constexpr int numSamples = 200;
    const auto expected = makeDelayedRamp (numSamples, length);

    DelayLine delayLine (length);

    SECTION ("back and push")
    {
        std::vector<float> output;

        for (int s = 0; s < numSamples; ++s)
        {
            output.push_back (delayLine.back (0));
            delayLine.push (static_cast<float> (s + 1), 0);
        }

        CHECK (output == expected);
    }

    SECTION ("processBuffer, with consecutive buffers")
    {
        const auto input = TestUtils::makeRamp (1, numSamples);
        juce::AudioBuffer<float> output (1, numSamples);

        for (int start = 0; start < numSamples; start += 50)
            delayLine.processBuffer (input.getReadPointer (0, start), output.getWritePointer (0, start), 50, 0);

        CHECK (TestUtils::toVector (output) == expected);
    }
}

TEST_CASE ("Delay line processes all channels independently", "[DelayLine][known-bug]")
{
    const auto length = GENERATE (1, 5);
    CAPTURE (length);

    constexpr int numSamples = 20;
    DelayLine delayLine (length, 2);

    auto input = TestUtils::makeRamp (2, numSamples);
    input.applyGain (1, 0, numSamples, -1.0f);
    juce::AudioBuffer<float> output (2, numSamples);

    juce::dsp::AudioBlock<float> inputBlock (input), outputBlock (output);
    delayLine.processBlock (inputBlock, outputBlock);

    auto expected = makeDelayedRamp (numSamples, length);
    CHECK (TestUtils::toVector (output, 0) == expected);

    for (auto& sample : expected)
        sample = -sample;

    CHECK (TestUtils::toVector (output, 1) == expected);
}

// Known bug: the samples are written through a cached pointer, so the juce::AudioBuffer still considers itself cleared and
// ignores the call to clear()
TEST_CASE ("Delay line is silent after a reset", "[DelayLine][known-bug]")
{
    constexpr int numSamples = 20;
    DelayLine delayLine (5);

    const auto ramp    = TestUtils::makeRamp (1, numSamples);
    const auto silence = TestUtils::makeConstant (1, numSamples, 0.0f);
    juce::AudioBuffer<float> output (1, numSamples);

    delayLine.processBuffer (ramp.getReadPointer (0), output.getWritePointer (0), numSamples, 0);
    delayLine.reset();
    delayLine.processBuffer (silence.getReadPointer (0), output.getWritePointer (0), numSamples, 0);

    CHECK (TestUtils::toVector (output) == TestUtils::toVector (silence));
}
