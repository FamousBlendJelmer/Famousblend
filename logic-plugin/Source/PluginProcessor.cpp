#include "PluginProcessor.h"
#include "PluginEditor.h"

SplitterProcessor::SplitterProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::mono(),   true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SplitterState", createParameterLayout())
{
    modeParam   = apvts.getRawParameterValue ("mode");
    semiCoarse  = apvts.getRawParameterValue ("semiCoarse");
    semiFine    = apvts.getRawParameterValue ("semiFine");
    hzCoarse    = apvts.getRawParameterValue ("hzCoarse");
    hzFine      = apvts.getRawParameterValue ("hzFine");
    widthParam  = apvts.getRawParameterValue ("width");
    swapParam   = apvts.getRawParameterValue ("swap");
    outputParam = apvts.getRawParameterValue ("output");
}

juce::AudioProcessorValueTreeState::ParameterLayout SplitterProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto withText = [] (const String& label, std::function<String (float)> fn)
    {
        return AudioParameterFloatAttributes()
                   .withLabel (label)
                   .withStringFromValueFunction ([fn] (float v, int) { return fn (v); });
    };

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Stap-eenheid",
                                                        StringArray { "Halve tonen", "Hz" }, 0));

    // Halve-toonmodus: GROF = hele halve tonen, FIJN = cents (1/100 halve toon)
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "semiCoarse", 1 }, "Stap grof (halve tonen)",
                                                       NormalisableRange<float> (0.0f, 24.0f, 1.0f), 1.0f,
                                                       withText ("st", [] (float v) { return String (roundToInt (v)) + " st"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "semiFine", 1 }, "Stap fijn (cent)",
                                                       NormalisableRange<float> (0.0f, 99.0f, 1.0f), 0.0f,
                                                       withText ("ct", [] (float v) { return "+" + String (roundToInt (v)) + " ct"; })));

    // Hz-modus: GROF = stappen van 100 Hz, FIJN = stappen van 1 Hz. Totaal 1 – 5000 Hz.
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "hzCoarse", 1 }, "Stap grof (Hz)",
                                                       NormalisableRange<float> (0.0f, 5000.0f, 100.0f), 100.0f,
                                                       withText ("Hz", [] (float v) { return String (roundToInt (v)) + " Hz"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "hzFine", 1 }, "Stap fijn (Hz)",
                                                       NormalisableRange<float> (0.0f, 99.0f, 1.0f), 0.0f,
                                                       withText ("Hz", [] (float v) { return "+" + String (roundToInt (v)) + " Hz"; })));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "width", 1 }, "Breedte",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
                                                       withText ("%", [] (float v) { return String (roundToInt (v)) + " %"; })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "swap", 1 }, "Wissel L/R", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output",
                                                       NormalisableRange<float> (-18.0f, 6.0f, 0.01f), 0.0f,
                                                       withText ("dB", [] (float v) { return String (v, 1) + " dB"; })));
    return layout;
}

SplitSettings SplitterProcessor::getSettings() const noexcept
{
    SplitSettings s;
    s.mode = modeParam->load() > 0.5f ? SplitSettings::Mode::hertz : SplitSettings::Mode::semitones;
    s.stepSemitones = juce::jmax (minStepSemitones, semiCoarse->load() + semiFine->load() / 100.0f);
    s.stepHz = juce::jlimit (minStepHz, maxStepHz, hzCoarse->load() + hzFine->load());
    s.width = widthParam->load() / 100.0f;
    s.swap = swapParam->load() > 0.5f;
    return s;
}

bool SplitterProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Uitgang altijd stereo. Ingang mono (bedoeld gebruik) of stereo (wordt eerst naar mono gemengd),
    // zodat de plug-in ook op een stereospoor in Logic kan.
    const auto& in = layouts.getMainInputChannelSet();
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void SplitterProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    splitter.prepare (sampleRate);
    splitter.setSettings (getSettings());
    binWidthHz = splitter.getBinWidthHz();
    setLatencySamples (splitter.getLatencySamples());

    monoBuffer.setSize (1, samplesPerBlock);
    outputGain.reset (sampleRate, 0.05);
    outputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));
}

double SplitterProcessor::getTailLengthSeconds() const
{
    return getSampleRate() > 0.0 ? (double) getLatencySamples() / getSampleRate() : 0.0;
}

void SplitterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();
    if (buffer.getNumChannels() < 2 || numIn < 1)
        return;

    if (monoBuffer.getNumSamples() < numSamples)
        monoBuffer.setSize (1, numSamples, false, false, true); // alleen als de host een groter blok stuurt dan aangekondigd

    // Ingang naar mono
    auto* mono = monoBuffer.getWritePointer (0);
    juce::FloatVectorOperations::copy (mono, buffer.getReadPointer (0), numSamples);
    if (numIn > 1)
    {
        juce::FloatVectorOperations::add (mono, buffer.getReadPointer (1), numSamples);
        juce::FloatVectorOperations::multiply (mono, 0.5f, numSamples);
    }

    splitter.setSettings (getSettings());

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    splitter.process (mono, L, R, numSamples);

    outputGain.setTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));
    if (outputGain.isSmoothing())
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float g = outputGain.getNextValue();
            L[i] *= g;
            R[i] *= g;
        }
    }
    else
    {
        const float g = outputGain.getTargetValue();
        juce::FloatVectorOperations::multiply (L, g, numSamples);
        juce::FloatVectorOperations::multiply (R, g, numSamples);
    }

    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);
}

void SplitterProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void SplitterProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* SplitterProcessor::createEditor()
{
    return new SplitterEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SplitterProcessor();
}
