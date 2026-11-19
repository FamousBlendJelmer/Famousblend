#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr float bias = 0.22f;                   // asymmetrie → even harmonischen ("buiswarmte")
    const float biasOffset = std::tanh (bias);
    const float biasSlope  = 1.0f - biasOffset * biasOffset; // helling van tanh rond de bias

    constexpr float bodyFreq = 150.0f;
    constexpr float airFreq  = 7000.0f;
}

float WarmthProcessor::saturate (float x) noexcept
{
    return (std::tanh (x + bias) - biasOffset) / biasSlope;
}

WarmthProcessor::WarmthProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "WarmthState", createParameterLayout())
{
    driveParam  = apvts.getRawParameterValue ("drive");
    bodyParam   = apvts.getRawParameterValue ("body");
    airParam    = apvts.getRawParameterValue ("air");
    mixParam    = apvts.getRawParameterValue ("mix");
    outputParam = apvts.getRawParameterValue ("output");
}

juce::AudioProcessorValueTreeState::ParameterLayout WarmthProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto dB = AudioParameterFloatAttributes()
                  .withLabel ("dB")
                  .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; });
    auto pct = AudioParameterFloatAttributes()
                   .withLabel ("%")
                   .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; });

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "Drive",
                                                       NormalisableRange<float> (0.0f, 24.0f, 0.01f), 6.0f, dB));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "body", 1 }, "Body",
                                                       NormalisableRange<float> (-6.0f, 6.0f, 0.01f), 2.0f, dB));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "air", 1 }, "Air",
                                                       NormalisableRange<float> (-9.0f, 6.0f, 0.01f), -1.5f, dB));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output",
                                                       NormalisableRange<float> (-18.0f, 6.0f, 0.01f), 0.0f, dB));
    return layout;
}

bool WarmthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void WarmthProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    const auto numChannels = (juce::uint32) juce::jmin (maxChannels, getTotalNumOutputChannels());
    const juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, numChannels };

    oversampling.reset();
    oversampling.initProcessing ((size_t) samplesPerBlock);
    const auto latency = (int) oversampling.getLatencyInSamples();
    setLatencySamples (latency);

    bodyFilter.prepare (spec);
    airFilter.prepare (spec);
    dcBlocker.prepare (spec);
    *dcBlocker.state = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass (sampleRate, 12.0f);
    updateFilters (true);

    dryWet.prepare (spec);
    dryWet.setMixingRule (juce::dsp::DryWetMixingRule::balanced);
    dryWet.setWetLatency ((float) latency);

    outputGain.prepare (spec);
    outputGain.setRampDurationSeconds (0.05);
    outputGain.setGainDecibels (outputParam->load());

    const double osRate = sampleRate * (double) oversampling.getOversamplingFactor();
    driveGain.reset (osRate, 0.05);
    driveMakeup.reset (osRate, 0.05);
    const float g = juce::Decibels::decibelsToGain (driveParam->load());
    driveGain.setCurrentAndTargetValue (g);
    driveMakeup.setCurrentAndTargetValue (std::pow (g, -0.75f));
}

void WarmthProcessor::updateFilters (bool force)
{
    const float body = bodyParam->load();
    const float air  = airParam->load();
    using Coeffs = juce::dsp::IIR::Coefficients<float>;

    if (force || ! juce::exactlyEqual (body, lastBody))
    {
        *bodyFilter.state = *Coeffs::makeLowShelf (currentSampleRate, bodyFreq, 0.707f,
                                                   juce::Decibels::decibelsToGain (body));
        lastBody = body;
    }
    if (force || ! juce::exactlyEqual (air, lastAir))
    {
        *airFilter.state = *Coeffs::makeHighShelf (currentSampleRate, airFreq, 0.6f,
                                                   juce::Decibels::decibelsToGain (air));
        lastAir = air;
    }
}

void WarmthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    updateFilters (false);

    const float g = juce::Decibels::decibelsToGain (driveParam->load());
    driveGain.setTargetValue (g);
    driveMakeup.setTargetValue (std::pow (g, -0.75f)); // gedeeltelijke auto-gain: luider bij meer drive, maar beheerst
    dryWet.setWetMixProportion (mixParam->load() / 100.0f);
    outputGain.setGainDecibels (outputParam->load());

    juce::dsp::AudioBlock<float> block (buffer);
    auto io = block.getSubsetChannelBlock (0, (size_t) juce::jmin (maxChannels, (int) block.getNumChannels()));

    dryWet.pushDrySamples (io);

    bodyFilter.process (juce::dsp::ProcessContextReplacing<float> (io));

    // Saturatie op 2x samplerate om aliasing te beperken.
    auto up = oversampling.processSamplesUp (io);
    const auto numCh = up.getNumChannels();
    const auto numSamples = up.getNumSamples();

    for (size_t i = 0; i < numSamples; ++i)
    {
        const float gain   = driveGain.getNextValue();
        const float makeup = driveMakeup.getNextValue();
        for (size_t ch = 0; ch < numCh; ++ch)
        {
            auto* d = up.getChannelPointer (ch);
            d[i] = saturate (d[i] * gain) * makeup;
        }
    }

    oversampling.processSamplesDown (io);

    airFilter.process (juce::dsp::ProcessContextReplacing<float> (io));
    dcBlocker.process (juce::dsp::ProcessContextReplacing<float> (io));

    dryWet.mixWetSamples (io);
    outputGain.process (juce::dsp::ProcessContextReplacing<float> (io));
}

void WarmthProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void WarmthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* WarmthProcessor::createEditor()
{
    return new WarmthEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new WarmthProcessor();
}
