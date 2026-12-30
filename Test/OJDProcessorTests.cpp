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
#include "OJDProcessor.h"
#include "TestUtils.h"

using Catch::Matchers::WithinAbs;

constexpr double sampleRate = 44100.0;
constexpr int    blockSize  = 512;

/** The complete OJD signal path, ready to process */
class TestOJD
{
public:
    explicit TestOJD (int numChannels = 1, double sampleRateToUse = sampleRate)
    {
        const auto channelSet = juce::AudioChannelSet::canonicalChannelSet (numChannels);
        REQUIRE (processor.setBusesLayout ({ { channelSet }, { channelSet } }));

        static_cast<juce::AudioProcessor&> (processor).prepareToPlay (sampleRateToUse, blockSize);

        // Process a silent block, so that no bypass fade is pending
        auto silence = TestUtils::makeConstant (numChannels, blockSize, 0.0f);
        process (silence);
    }

    ~TestOJD()
    {
        // The constructor of the processor sends a request to the server. Deleting the processor before it's answered
        // could crash, see MessageOfTheDayTests.cpp, which would affect all tests here. This can be removed when that is fixed.
        processor.getMessageOfTheDay (60000);
    }

    /** Sets a parameter to a normalised 0 to 1 value */
    void set (const juce::String& id, float normalisedValue)
    {
        processor.parameters.getParameter (id)->setValueNotifyingHost (normalisedValue);
    }

    void process (juce::AudioBuffer<float>& buffer, int numSamplesPerBlock = blockSize)
    {
        TestUtils::process (processor, buffer, numSamplesPerBlock);
    }

    OJDAudioProcessor processor;
};

using Drive  = OJDParameters::Sliders::Drive;
using Tone   = OJDParameters::Sliders::Tone;
using Volume = OJDParameters::Sliders::Volume;
using HpLp   = OJDParameters::Switches::HpLp;
using Bypass = OJDParameters::Switches::Bypass;

TEST_CASE ("OJD supports mono and stereo", "[OJD]")
{
    TestOJD ojd;

    const auto isSupported = [&] (const juce::AudioChannelSet& in, const juce::AudioChannelSet& out)
    {
        return ojd.processor.isBusesLayoutSupported ({ { in }, { out } });
    };

    const auto mono   = juce::AudioChannelSet::mono();
    const auto stereo = juce::AudioChannelSet::stereo();

    CHECK (isSupported (mono, mono));
    CHECK (isSupported (stereo, stereo));
    CHECK_FALSE (isSupported (mono, stereo));
    CHECK_FALSE (isSupported (stereo, mono));
    CHECK_FALSE (isSupported (juce::AudioChannelSet::create5point1(), juce::AudioChannelSet::create5point1()));
}

TEST_CASE ("OJD output is finite and audible for all extreme settings", "[OJD]")
{
    TestOJD ojd (1, GENERATE (44100.0, 96000.0));

    for (auto drive : { 0.0f, 1.0f })
    {
        for (auto tone : { 0.0f, 1.0f })
        {
            for (auto hpLp : { 0.0f, 1.0f })
            {
                CAPTURE (drive, tone, hpLp);
                ojd.set (Drive::id, drive);
                ojd.set (Tone::id, tone);
                ojd.set (HpLp::id, hpLp);

                auto buffer = TestUtils::makeSine (1, 8192, 440.0, sampleRate, 1.0f);
                ojd.process (buffer);

                CHECK (TestUtils::allSamplesAreFinite (buffer));
                CHECK (buffer.getMagnitude (0, buffer.getNumSamples()) > 0.001f);
                CHECK (buffer.getMagnitude (0, buffer.getNumSamples()) < 10.0f);
            }
        }
    }
}

TEST_CASE ("OJD output is silent for a silent input", "[OJD]")
{
    TestOJD ojd;
    ojd.set (Drive::id, 1.0f);

    auto buffer = TestUtils::makeConstant (1, 8192, 0.0f);
    ojd.process (buffer);
    CHECK_THAT (buffer.getMagnitude (0, buffer.getNumSamples()), WithinAbs (0.0f, 1e-7));
}

TEST_CASE ("OJD volume has a range of 40 dB", "[OJD]")
{
    TestOJD ojd;

    const auto measureLevel = [&] (float volume)
    {
        ojd.set (Volume::id, volume);
        auto buffer = TestUtils::makeSine (1, 44100, 441.0, sampleRate, 0.1f);
        ojd.process (buffer);
        // Skip the beginning, which contains the end of the previous signal. 22050 samples are 220.5 periods.
        return juce::Decibels::gainToDecibels (buffer.getRMSLevel (0, 22050, 22050));
    };

    const auto quiet = measureLevel (0.0f);
    const auto loud  = measureLevel (1.0f);
    CHECK_THAT (loud - quiet, WithinAbs (40.0f, 0.05));
}

TEST_CASE ("OJD drive adds harmonics", "[OJD]")
{
    TestOJD ojd;

    // The level of the third harmonic relative to the fundamental
    const auto measureDistortion = [&] (float drive)
    {
        ojd.set (Drive::id, drive);
        auto buffer = TestUtils::makeSine (1, 44100, 441.0, sampleRate, 0.01f);
        ojd.process (buffer);

        const juce::AudioBuffer<float> settled (buffer.getArrayOfWritePointers(), 1, 22100, 22000);
        return std::abs (TestUtils::frequencyResponse (settled, 1323.0, sampleRate))
             / std::abs (TestUtils::frequencyResponse (settled, 441.0, sampleRate));
    };

    const auto low  = measureDistortion (0.0f);
    const auto high = measureDistortion (1.0f);
    CAPTURE (low, high);
    CHECK (low < 0.05);
    CHECK (high > 0.1);
}

TEST_CASE ("OJD processes both stereo channels like a mono signal", "[OJD]")
{
    TestOJD mono (1), stereo (2);

    auto monoBuffer   = TestUtils::makeSine (1, 4096, 440.0, sampleRate, 0.5f);
    auto stereoBuffer = TestUtils::makeSine (2, 4096, 440.0, sampleRate, 0.5f);
    mono  .process (monoBuffer);
    stereo.process (stereoBuffer);

    for (int s = 0; s < monoBuffer.getNumSamples(); ++s)
    {
        REQUIRE_THAT (stereoBuffer.getSample (0, s), WithinAbs (monoBuffer.getSample (0, s), 1e-6));
        REQUIRE_THAT (stereoBuffer.getSample (1, s), WithinAbs (monoBuffer.getSample (0, s), 1e-6));
    }
}

TEST_CASE ("OJD output doesn't depend on the block size", "[OJD]")
{
    TestOJD reference, ojd;

    auto referenceBuffer = TestUtils::makeSine (1, 4096, 440.0, sampleRate, 0.5f);
    auto buffer = referenceBuffer;
    reference.process (referenceBuffer);
    ojd.process (buffer, 37);

    for (int s = 0; s < buffer.getNumSamples(); ++s)
        REQUIRE_THAT (buffer.getSample (0, s), WithinAbs (referenceBuffer.getSample (0, s), 1e-5));
}

// Known bug: the delay line always delays by one sample
TEST_CASE ("OJD delays the bypassed signal by the reported latency", "[OJD][Bypass][known-bug]")
{
    const auto numChannels = GENERATE (1, 2);
    CAPTURE (numChannels);

    TestOJD ojd (numChannels);
    const auto latency = ojd.processor.getLatencySamples();
    REQUIRE (latency > 1);
    CAPTURE (latency);

    ojd.set (Bypass::id, 1.0f);

    // The first bypassed block contains the fade
    auto firstBlock  = TestUtils::makeRamp (numChannels, blockSize);
    auto secondBlock = TestUtils::makeRamp (numChannels, blockSize, blockSize);
    ojd.process (firstBlock);
    ojd.process (secondBlock);

    const auto expected = TestUtils::makeRamp (numChannels, blockSize, blockSize - latency);

    for (int c = 0; c < numChannels; ++c)
        CHECK (TestUtils::toVector (secondBlock, c) == TestUtils::toVector (expected, c));
}
