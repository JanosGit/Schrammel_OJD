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

#include "OJDProcessor.h"
#include "OJDWebEditor.h"

// To avoid extremely much typing when assigning filter coefficients
using BiquadCoeffs = juce::dsp::IIR::ArrayCoefficients<float>;

OJDAudioProcessor::OJDAudioProcessor()
  : rawValueDrive  (*parameters.getRawParameterValue (OJDParameters::Sliders::Drive::id)),
    rawValueTone   (*parameters.getRawParameterValue (OJDParameters::Sliders::Tone::id)),
    rawValueVolume (*parameters.getRawParameterValue (OJDParameters::Sliders::Volume::id)),
    rawValueHpLp   (*parameters.getRawParameterValue (OJDParameters::Switches::HpLp::id))
{
    // setup always constant elements in the chain
    chain.get<preWaveshaperGain>().setGainLinear (11.0f);

    // If the drive or hp/lp mode changes, some allocating biquad coefficient recalculation is done. The parameter
    // listener callback is used for this
    parameters.addParameterListener (OJDParameters::Sliders::Drive::id, this);
    parameters.addParameterListener (OJDParameters::Switches::HpLp::id, this);

    // Add a subtree where the editor stores some states
    parameters.state.appendChild (OJDWebEditor::createUIStateSubtree(), nullptr);

    // Try to reach the schrammel server to find out if there is e.g. an update message to display
    checkForMessageOfTheDay();
}

void OJDAudioProcessor::prepareResources (bool sampleRateChanged, bool maxBlockSizeChanged, bool numChannelsChanged)
{
    if (numChannelsChanged)
    {
        jassert (getTotalNumOutputChannels() == getTotalNumInputChannels());
        numChannels = getTotalNumInputChannels();
    }

    juce::ignoreUnused (sampleRateChanged, maxBlockSizeChanged);

    auto spec = createProcessSpec (numChannels);

    chain.prepare (spec);
    recalculateFilters();

    // Some fixed coefficients
    *chain.get<hpf30>()  .state = BiquadCoeffs::makeFirstOrderHighPass (spec.sampleRate, 30.0f);
    *chain.get<lpf6_3k>().state = BiquadCoeffs::makeFirstOrderLowPass  (spec.sampleRate, 6.3e3f);

    updateParametersForProcessorChain();

    // Computing the chains latency. The oversampling in the waveshaper might introduce fractional sample delay
    const auto waveshaperLatency = chain.get<waveshaper>().getLatencyInSamples();
    setLatencySamples (static_cast<int> (waveshaperLatency));
}


bool OJDAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto mono   = juce::AudioChannelSet::mono();
    auto stereo = juce::AudioChannelSet::stereo();

    // We are supporting mono -> mono or stereo -> stereo setups
    return (layouts.getMainInputChannelSet() == mono   && layouts.getMainOutputChannelSet() == mono) ||
           (layouts.getMainInputChannelSet() == stereo && layouts.getMainOutputChannelSet() == stereo) ;
}

void OJDAudioProcessor::processBlock (juce::dsp::AudioBlock<float>& block)
{
    juce::ScopedNoDenormals noDenormals;
    juce::dsp::ProcessContextReplacing<float> context (block);

    updateParametersForProcessorChain();

    chain.process (context);
}


juce::AudioProcessorEditor* OJDAudioProcessor::createEditor()
{
    return new OJDWebEditor (*this);
}

void OJDAudioProcessor::checkForMessageOfTheDay()
{
    auto& settingsManager = *jb::SettingsManager::getInstance();
    auto lastVersion = settingsManager.getInt64Setting ("LastMOTDVersionDisplayed", -1);

    infoAndUpdateMessage = messageOfTheDay.checkForNewMessages (lastVersion);
}

std::unique_ptr<jb::MessageOfTheDay::InfoAndUpdate> OJDAudioProcessor::getMessageOfTheDay (int timeoutMilliseconds)
{
    // The message has already been read
    if (!infoAndUpdateMessage.valid())
        return nullptr;

    auto waitDuration = std::chrono::milliseconds (timeoutMilliseconds);

    if (infoAndUpdateMessage.wait_for (waitDuration) == std::future_status::ready)
        return std::make_unique<jb::MessageOfTheDay::InfoAndUpdate> (infoAndUpdateMessage.get());

    // Timeout has been reached
    return nullptr;
}

void OJDAudioProcessor::updateParametersForProcessorChain()
{
    // Drive – coefficients are computed in the parameterChanged callback, therefore we need the lock
    if (biquadParametersUpdated.load() && biquadParameterLock.tryEnter())
    {
        *chain.get<biquadPreDriveBoost>().state   = biquadPreDriveBoostCoeffs;
        *chain.get<biquadPreDriveNotch>().state   = biquadPreDriveNotchCoeffs;
        *chain.get<biquadPostDriveBoost1>().state = biquadPostDriveBoost1Coeffs;
        *chain.get<biquadPostDriveBoost2>().state = biquadPostDriveBoost2Coeffs;
        *chain.get<biquadPostDriveBoost3>().state = biquadPostDriveBoost3Coeffs;

        biquadParametersUpdated.store (false);
        biquadParameterLock.exit();
    }

    // Tone
    chain.get<tone>().setHpLpMode (OJDParameters::Switches::HpLp::getModeFromRaw (rawValueHpLp));
    chain.get<tone>().setTone     (OJDParameters::Sliders::normaliseRawValue (rawValueTone));

    // Volume
    chain.get<volume>().setGainDecibels (OJDParameters::Sliders::Volume::dBValueFromRawValue (rawValueVolume));
}

void OJDAudioProcessor::recalculateFilters()
{
    const auto sr = getSampleRate();
    if (juce::exactlyEqual (sr, 0.0))
        return;

    const auto mode            = OJDParameters::Switches::HpLp::getModeFromRaw(rawValueHpLp);
    const auto driveNormalised = OJDParameters::Sliders::normaliseRawValue (rawValueDrive);
    const auto driveSquared    = driveNormalised * driveNormalised;
    const auto isHp            = mode == ToneStack::Mode::hp;

    struct PeakFilter
    {
        float freq, q, gainDb;
    };

    const auto makeCoeffs = [sr] (const PeakFilter& filter)
    {
        return BiquadCoeffs::makePeakFilter (sr, filter.freq, filter.q, juce::Decibels::decibelsToGain (filter.gainDb));
    };

    const auto preDriveBoost = makeCoeffs ({ .freq   = -1400.0f * driveSquared + 500.0f * driveNormalised + 1600.0f,
                                             .q      = -0.1f * driveNormalised + 0.15f,
                                             .gainDb = 32.0f * driveNormalised + 4.0f });

    const auto preDriveNotch = makeCoeffs ({ .freq   = 8e3f,
                                             .q      = 0.8f,
                                             .gainDb = -5.0f * driveSquared });

    const auto postDriveBoost1 = makeCoeffs ({ .freq   = isHp ? 2052.0f : 2781.0f,
                                               .q      = 0.5f,
                                               .gainDb = isHp ? 4.6f : 4.38f });

    const auto postDriveBoost2 = makeCoeffs ({ .freq   = 74.0f,
                                               .q      = 0.2f,
                                               .gainDb = 7.38f * driveNormalised + 8.12f });

    const auto postDriveBoost3 = makeCoeffs ({ .freq   = 2935.0f,
                                               .q      = 0.1f,
                                               .gainDb = isHp ? 10.0f : 16.9f });

    // Only hold the lock while handing over the new coefficients
    {
        juce::SpinLock::ScopedLockType scopedLock (biquadParameterLock);

        biquadPreDriveBoostCoeffs   = preDriveBoost;
        biquadPreDriveNotchCoeffs   = preDriveNotch;
        biquadPostDriveBoost1Coeffs = postDriveBoost1;
        biquadPostDriveBoost2Coeffs = postDriveBoost2;
        biquadPostDriveBoost3Coeffs = postDriveBoost3;
    }

    biquadParametersUpdated.store(true);
}

void OJDAudioProcessor::parameterChanged (const juce::String& parameterID, float)
{
    jassert (parameterID == OJDParameters::Sliders::Drive::id || parameterID == OJDParameters::Switches::HpLp::id);
    juce::ignoreUnused (parameterID);

    recalculateFilters();
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OJDAudioProcessor();
}
