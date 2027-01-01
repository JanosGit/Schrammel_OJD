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

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "TestUtils.h"
#include "ToneStack.h"

using Catch::Matchers::WithinAbs;

static void prepare (ToneStack& toneStack, double sampleRate, int blockSize, int numChannels = 1)
{
    toneStack.prepare ({ sampleRate, static_cast<juce::uint32> (blockSize), static_cast<juce::uint32> (numChannels) });
}

/**
 * The tone stack is the sum of a first order lowpass and a scaled first order highpass with the same cutoff frequency.
 * They are designed with the bilinear transform, which warps the frequency axis.
 */
static double expectedMagnitude (ToneStack::Mode mode, float tone, double frequency, double sampleRate)
{
    const auto cutoff = mode == ToneStack::hp ? 358.0 : 160.0;
    const auto gain   = (mode == ToneStack::hp ? 0.7 : 0.2) * tone;

    const auto warp = [sampleRate] (double f) { return std::tan (juce::MathConstants<double>::pi * f / sampleRate); };
    const std::complex<double> s (0.0, warp (frequency) / warp (cutoff));

    return std::abs ((1.0 + gain * s) / (1.0 + s));
}

TEST_CASE ("Tone stack has the expected frequency response", "[ToneStack]")
{
    const auto sampleRate = GENERATE (44100.0, 96000.0);
    const auto mode       = GENERATE (ToneStack::lp, ToneStack::hp);
    const auto tone       = GENERATE (0.0f, 0.5f, 1.0f);

    ToneStack toneStack;
    prepare (toneStack, sampleRate, 512);
    toneStack.setHpLpMode (mode);
    toneStack.setTone (tone);

    auto impulseResponse = TestUtils::makeImpulse (1, 16384);
    TestUtils::process (toneStack, impulseResponse, 512);

    for (auto frequency : { 0.0, 50.0, 160.0, 358.0, 1000.0, 5000.0, 15000.0 })
    {
        CAPTURE (sampleRate, mode == ToneStack::hp, tone, frequency);
        CHECK_THAT (std::abs (TestUtils::frequencyResponse (impulseResponse, frequency, sampleRate)),
                    WithinAbs (expectedMagnitude (mode, tone, frequency, sampleRate), 1e-3));
    }
}

TEST_CASE ("Tone stack keeps its mode when it's prepared again", "[ToneStack]")
{
    ToneStack toneStack;
    prepare (toneStack, 44100.0, 512);
    toneStack.setHpLpMode (ToneStack::hp);
    prepare (toneStack, 96000.0, 512);

    auto impulseResponse = TestUtils::makeImpulse (1, 16384);
    TestUtils::process (toneStack, impulseResponse, 512);

    CHECK_THAT (std::abs (TestUtils::frequencyResponse (impulseResponse, 1000.0, 96000.0)),
                WithinAbs (expectedMagnitude (ToneStack::hp, 1.0f, 1000.0, 96000.0), 1e-3));
}

TEST_CASE ("Tone stack output doesn't depend on the block size", "[ToneStack]")
{
    auto reference = TestUtils::makeSine (1, 2048, 440.0, 44100.0, 1.0f);
    auto buffer = reference;

    ToneStack referenceToneStack, toneStack;
    prepare (referenceToneStack, 44100.0, 2048);
    prepare (toneStack, 44100.0, 64);

    // 2048 is a multiple of 64, so all blocks have the maximum size
    TestUtils::process (referenceToneStack, reference, 2048);
    TestUtils::process (toneStack, buffer, 64);

    for (int s = 0; s < buffer.getNumSamples(); ++s)
        REQUIRE_THAT (buffer.getSample (0, s), WithinAbs (reference.getSample (0, s), 1e-6));
}

TEST_CASE ("Tone stack handles blocks smaller than the maximum block size", "[ToneStack]")
{
    auto reference = TestUtils::makeSine (1, 2048, 440.0, 44100.0, 1.0f);
    auto buffer = reference;

    ToneStack referenceToneStack, toneStack;
    prepare (referenceToneStack, 44100.0, 2048);
    prepare (toneStack, 44100.0, 512);

    TestUtils::process (referenceToneStack, reference, 2048);
    TestUtils::process (toneStack, buffer, 37);

    for (int s = 0; s < buffer.getNumSamples(); ++s)
        REQUIRE_THAT (buffer.getSample (0, s), WithinAbs (reference.getSample (0, s), 1e-6));
}

TEST_CASE ("Tone stack processes all channels independently", "[ToneStack]")
{
    ToneStack toneStack;
    prepare (toneStack, 44100.0, 512, 2);

    auto buffer = TestUtils::makeImpulse (2, 512);
    buffer.clear (1, 0, 512);
    TestUtils::process (toneStack, buffer, 512);

    CHECK (buffer.getMagnitude (0, 0, 512) > 0.1f);
    CHECK_THAT (buffer.getMagnitude (1, 0, 512), WithinAbs (0.0f, 0.0));
}

TEST_CASE ("Tone stack is silent after a reset", "[ToneStack]")
{
    ToneStack toneStack;
    prepare (toneStack, 44100.0, 512);

    auto buffer = TestUtils::makeConstant (1, 512, 1.0f);
    TestUtils::process (toneStack, buffer, 512);
    toneStack.reset();

    buffer.clear();
    TestUtils::process (toneStack, buffer, 512);
    CHECK_THAT (buffer.getMagnitude (0, 512), WithinAbs (0.0f, 0.0));
}
