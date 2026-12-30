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

#include <cstddef>
#include <new>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "PluginBase/PluginAudioProcessorBase.h"
#include "TestUtils.h"

using Catch::Matchers::WithinAbs;

struct TestParameters
{
    struct Bypass
    {
        inline static const juce::String id { "Bypass" };
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        return { std::make_unique<juce::AudioParameterBool> (Bypass::id, "Bypass", false) };
    }

    static juce::StringArray getPresetManagerParameters() { return {}; }
};

/** A processor that doubles its input, so that processed and bypassed samples can be told apart */
class DoublingProcessor : public jb::PluginAudioProcessorBase<TestParameters>
{
public:
    explicit DoublingProcessor (int latencyToReport) : latency (latencyToReport) {}

    void prepareResources (bool, bool, bool) override                 { setLatencySamples (latency); }
    void processBlock (juce::dsp::AudioBlock<float>& block) override  { block.multiplyBy (2.0f); }
    juce::AudioProcessorEditor* createEditor() override               { return nullptr; }

    using juce::AudioProcessor::processBlock;

    void setBypassed (bool shouldBeBypassed)
    {
        parameters.getParameter (TestParameters::Bypass::id)->setValueNotifyingHost (shouldBeBypassed ? 1.0f : 0.0f);
    }

private:
    const int latency;
};

constexpr int rampLength = 128;

/** Prepares the processor and processes a silent block, so that no fade is pending */
static void prepare (DoublingProcessor& processor, int blockSize)
{
    static_cast<juce::AudioProcessor&> (processor).prepareToPlay (44100.0, blockSize);

    auto silence = TestUtils::makeConstant (1, blockSize, 0.0f);
    TestUtils::process (processor, silence, blockSize);
}

// Known bug: lastBlockWasBypassed is read by the first block, but never initialised
TEST_CASE ("The first block isn't faded if the plugin isn't bypassed", "[Bypass][known-bug]")
{
    // The processor is created in memory with a known content. A member that isn't initialised keeps that content, so
    // the result must be the same for both values. Both are valid values for a bool.
    const auto memoryContent = GENERATE (0, 1);
    CAPTURE (memoryContent);

    struct Deleter
    {
        void operator() (void* memory) const { ::operator delete (memory, std::align_val_t (alignof (DoublingProcessor))); }
    };

    std::unique_ptr<void, Deleter> memory (::operator new (sizeof (DoublingProcessor), std::align_val_t (alignof (DoublingProcessor))));

    // The volatile access keeps the compiler from removing the writes
    auto* bytes = static_cast<volatile unsigned char*> (memory.get());

    for (size_t i = 0; i < sizeof (DoublingProcessor); ++i)
        bytes[i] = static_cast<unsigned char> (memoryContent);

    auto destroy = [] (DoublingProcessor* p) { p->~DoublingProcessor(); };
    std::unique_ptr<DoublingProcessor, decltype (destroy)> processor (new (memory.get()) DoublingProcessor (0), destroy);

    static_cast<juce::AudioProcessor&> (*processor).prepareToPlay (44100.0, rampLength);

    auto buffer = TestUtils::makeConstant (1, rampLength, 1.0f);
    TestUtils::process (*processor, buffer, rampLength);

    CHECK (TestUtils::toVector (buffer) == std::vector<float> (rampLength, 2.0f));
}

TEST_CASE ("The bypassed signal is delayed by the reported latency", "[Bypass]")
{
    const auto latency = GENERATE (0, 1, 5, 32);
    CAPTURE (latency);

    constexpr int blockSize = rampLength;

    DoublingProcessor processor (latency);
    prepare (processor, blockSize);
    REQUIRE (processor.getLatencySamples() == latency);

    // The first bypassed block contains the fade
    auto firstBlock  = TestUtils::makeRamp (1, blockSize);
    auto secondBlock = TestUtils::makeRamp (1, blockSize, blockSize);

    SECTION ("with the bypass parameter")
    {
        processor.setBypassed (true);
        TestUtils::process (processor, firstBlock, blockSize);
        TestUtils::process (processor, secondBlock, blockSize);
    }

    SECTION ("with processBlockBypassed")
    {
        juce::MidiBuffer midi;
        auto& baseProcessor = static_cast<juce::AudioProcessor&> (processor);
        baseProcessor.processBlockBypassed (firstBlock, midi);
        baseProcessor.processBlockBypassed (secondBlock, midi);
    }

    const auto expected = TestUtils::makeRamp (1, blockSize, blockSize - latency);
    CHECK (TestUtils::toVector (secondBlock) == TestUtils::toVector (expected));
}

TEST_CASE ("The bypassed signal doesn't contain samples from the last time the bypass was active", "[Bypass]")
{
    constexpr int blockSize = rampLength;

    DoublingProcessor processor (32);
    prepare (processor, blockSize);

    const auto process = [&] (bool bypassed, float value)
    {
        processor.setBypassed (bypassed);
        auto buffer = TestUtils::makeConstant (1, blockSize, value);
        TestUtils::process (processor, buffer, blockSize);
        return buffer.getMagnitude (0, blockSize);
    };

    // The delay line is still in use in the block that fades out of bypass, so it's filled with ones afterwards
    process (true, 1.0f);
    process (false, 1.0f);

    CHECK_THAT (process (false, 0.0f), WithinAbs (0.0f, 0.0));
    CHECK_THAT (process (true, 0.0f),  WithinAbs (0.0f, 0.0));
}

TEST_CASE ("Switching the bypass fades between the processed and the bypassed signal", "[Bypass]")
{
    // Without latency, the processed signal is a constant 2 and the bypassed signal a constant 1
    const auto blockSize = GENERATE (32, rampLength);
    CAPTURE (blockSize);

    DoublingProcessor processor (0);
    prepare (processor, blockSize);

    const auto checkFade = [&] (bool intoBypass)
    {
        CAPTURE (intoBypass);
        processor.setBypassed (intoBypass);

        auto buffer = TestUtils::makeConstant (1, blockSize, 1.0f);
        TestUtils::process (processor, buffer, blockSize);

        const auto from = intoBypass ? 2.0f : 1.0f;
        const auto to   = intoBypass ? 1.0f : 2.0f;

        for (int s = 0; s < blockSize; ++s)
        {
            const auto expected = juce::jmap (static_cast<float> (s) / static_cast<float> (blockSize), from, to);
            CAPTURE (s);
            REQUIRE_THAT (buffer.getSample (0, s), WithinAbs (expected, 1e-4));
        }

        auto nextBuffer = TestUtils::makeConstant (1, blockSize, 1.0f);
        TestUtils::process (processor, nextBuffer, blockSize);
        CHECK (TestUtils::toVector (nextBuffer) == std::vector<float> (static_cast<size_t> (blockSize), to));
    };

    checkFade (true);
    checkFade (false);
}

// Known bug: the gain ramps only cover the first 128 samples. Both signals are added with full gain in the rest of the block.
TEST_CASE ("Only the target signal is left after the bypass fade in a long block", "[Bypass][known-bug]")
{
    constexpr int blockSize = 512;

    DoublingProcessor processor (0);
    prepare (processor, blockSize);

    for (auto intoBypass : { true, false })
    {
        CAPTURE (intoBypass);
        processor.setBypassed (intoBypass);

        auto buffer = TestUtils::makeConstant (1, blockSize, 1.0f);
        TestUtils::process (processor, buffer, blockSize);

        const auto range = buffer.findMinMax (0, rampLength, blockSize - rampLength);
        const auto expected = intoBypass ? 1.0f : 2.0f;
        CHECK_THAT (range.getStart(), WithinAbs (expected, 1e-4));
        CHECK_THAT (range.getEnd(),   WithinAbs (expected, 1e-4));
    }
}
