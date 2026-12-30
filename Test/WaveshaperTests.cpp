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
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "TestUtils.h"
#include "Waveshaper.h"

using Catch::Matchers::WithinAbs;

constexpr double sampleRate = 44100.0;

static void prepare (Waveshaper& waveshaper, int blockSize, int numChannels = 1)
{
    waveshaper.prepare ({ sampleRate, static_cast<juce::uint32> (blockSize), static_cast<juce::uint32> (numChannels) });
}

//================ Transfer function ===================================================================================
// Known bug: an input of exactly 1.1 isn't covered by any of the branches and is returned unchanged
TEST_CASE ("Transfer function has the expected value at the section boundaries", "[Waveshaper][known-bug]")
{
    struct Boundary { float in, expected; };

    const auto [in, expected] = GENERATE (Boundary { -1.7f, -1.0f },
                                          Boundary { -0.3f, -0.3f },
                                          Boundary {  0.9f,  0.9f },
                                          Boundary {  1.1f,  1.0f });
    CAPTURE (in);

    const Waveshaper::TransferFunction f;
    constexpr auto inf = std::numeric_limits<float>::infinity();

    // The function is continuous, so the direct neighbours must have nearly the same value
    CHECK_THAT (f (std::nextafter (in, -inf)), WithinAbs (expected, 1e-5));
    CHECK_THAT (f (in),                        WithinAbs (expected, 1e-5));
    CHECK_THAT (f (std::nextafter (in, inf)),  WithinAbs (expected, 1e-5));
}

TEST_CASE ("Transfer function is linear for small values", "[Waveshaper]")
{
    const auto in = GENERATE (-0.25f, -0.1f, 0.0f, 0.1f, 0.5f, 0.875f);
    CHECK_THAT (Waveshaper::TransferFunction() (in), WithinAbs (in, 1e-6));
}

TEST_CASE ("Transfer function clips large values", "[Waveshaper]")
{
    const auto in = GENERATE (1.2f, 2.0f, 100.0f);
    CHECK_THAT (Waveshaper::TransferFunction() (in),         WithinAbs (1.0f, 1e-6));
    CHECK_THAT (Waveshaper::TransferFunction() (-in - 0.6f), WithinAbs (-1.0f, 1e-6));
}

TEST_CASE ("Transfer function has the expected soft knees", "[Waveshaper]")
{
    // Negative knee: x + x^2 / 2.8 - 0.3 with x = in + 0.3, positive knee: x - x^2 / 0.4 + 0.9 with x = in - 0.9
    CHECK_THAT (Waveshaper::TransferFunction() (-1.0f), WithinAbs (-0.825f, 1e-5));
    CHECK_THAT (Waveshaper::TransferFunction() (1.0f),  WithinAbs (0.975f, 1e-5));
}

TEST_CASE ("Transfer function never decreases", "[Waveshaper]")
{
    const Waveshaper::TransferFunction f;
    auto last = f (-3.0f);

    // The step size is a power of two, so none of the inputs is exactly one of the section boundaries
    for (float in = -3.0f; in <= 3.0f; in += 1.0f / 256.0f)
    {
        const auto out = f (in);
        CAPTURE (in);
        REQUIRE (out >= last - 1e-6f);
        last = out;
    }
}

//================ Oversampled processing ==============================================================================
TEST_CASE ("Waveshaper reports no latency before it's prepared", "[Waveshaper]")
{
    CHECK_THAT (Waveshaper().getLatencyInSamples(), WithinAbs (0.0f, 0.0));
}

TEST_CASE ("Waveshaper doesn't change quiet signals except for the reported latency", "[Waveshaper]")
{
    Waveshaper waveshaper;
    prepare (waveshaper, 512);

    auto buffer = TestUtils::makeImpulse (1, 4096, 0.1f);
    TestUtils::process (waveshaper, buffer, 512);

    const auto frequency = GENERATE (50.0, 200.0, 1000.0);
    CAPTURE (frequency);

    const auto response = TestUtils::frequencyResponse (buffer, frequency, sampleRate) / 0.1;
    const auto delay    = -std::arg (response) * sampleRate / (juce::MathConstants<double>::twoPi * frequency);

    CHECK_THAT (std::abs (response), WithinAbs (1.0, 0.01));
    CHECK (waveshaper.getLatencyInSamples() > 1.0f);
    CHECK_THAT (delay, WithinAbs (waveshaper.getLatencyInSamples(), 0.5));
}

TEST_CASE ("Waveshaper limits loud signals", "[Waveshaper]")
{
    Waveshaper waveshaper;
    prepare (waveshaper, 512);

    auto buffer = TestUtils::makeSine (1, 4096, 100.0, sampleRate, 20.0f);
    TestUtils::process (waveshaper, buffer, 512);

    const auto range = buffer.findMinMax (0, 0, buffer.getNumSamples());

    // The filters used for the oversampling overshoot a bit
    CHECK_THAT (range.getStart(), WithinAbs (-1.0f, 0.4));
    CHECK_THAT (range.getEnd(),   WithinAbs (1.0f, 0.4));
}

TEST_CASE ("Waveshaper output doesn't depend on the block size", "[Waveshaper]")
{
    auto reference = TestUtils::makeSine (1, 2048, 440.0, sampleRate, 2.0f);
    auto buffer = reference;

    Waveshaper referenceWaveshaper, waveshaper;
    prepare (referenceWaveshaper, 512);
    prepare (waveshaper, 512);

    TestUtils::process (referenceWaveshaper, reference, 512);
    TestUtils::process (waveshaper, buffer, 37);

    for (int s = 0; s < buffer.getNumSamples(); ++s)
        REQUIRE_THAT (buffer.getSample (0, s), WithinAbs (reference.getSample (0, s), 1e-5));
}

TEST_CASE ("Waveshaper is silent after a reset", "[Waveshaper]")
{
    Waveshaper waveshaper;
    prepare (waveshaper, 512);

    auto buffer = TestUtils::makeConstant (1, 512, 1.0f);
    TestUtils::process (waveshaper, buffer, 512);
    waveshaper.reset();

    buffer.clear();
    TestUtils::process (waveshaper, buffer, 512);
    CHECK_THAT (buffer.getMagnitude (0, 512), WithinAbs (0.0f, 1e-7));
}
