#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

// Famous Blend Warmth — warme buis/tape-achtige saturatie met body- en air-EQ.
//
// Signaalketen:  in ─┬─ Body (low shelf) ─ 2x oversampled saturatie ─ Air (high shelf) ─ DC-filter ─┬─ Mix ─ Output
//                    └──────────────────────────── dry (latency-gecompenseerd) ────────────────────┘
class WarmthProcessor final : public juce::AudioProcessor
{
public:
    WarmthProcessor();
    ~WarmthProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

    // Asymmetrische "buis"-curve: tanh met bias, zonder DC bij stilte en met eenheidsversterking rond 0.
    static float saturate (float x) noexcept;

private:
    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;

    void updateFilters (bool force);

    std::atomic<float>* driveParam  = nullptr;
    std::atomic<float>* bodyParam   = nullptr;
    std::atomic<float>* airParam    = nullptr;
    std::atomic<float>* mixParam    = nullptr;
    std::atomic<float>* outputParam = nullptr;

    static constexpr int maxChannels = 2;
    juce::dsp::Oversampling<float> oversampling { maxChannels, 1,
                                                  juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
                                                  true, true };

    Filter bodyFilter, airFilter, dcBlocker;
    juce::dsp::DryWetMixer<float> dryWet { 1024 };
    juce::dsp::Gain<float> outputGain;
    juce::SmoothedValue<float> driveGain, driveMakeup;

    double currentSampleRate = 44100.0;
    float lastBody = -1000.0f, lastAir = -1000.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WarmthProcessor)
};
