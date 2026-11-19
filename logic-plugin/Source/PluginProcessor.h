#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "SpectralSplitter.h"

// Famous Blend Splitter — mono in, stereo uit.
// Het spectrum wordt in banden verdeeld: om en om naar links en naar rechts.
// De bandbreedte ("stap") is in te stellen in halve tonen of in Hz (1 – 5000 Hz),
// met een knop voor grote stappen (GROF) en een voor kleine stappen (FIJN).
class SplitterProcessor final : public juce::AudioProcessor
{
public:
    SplitterProcessor();
    ~SplitterProcessor() override = default;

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
    double getTailLengthSeconds() const override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Leest de huidige knopstanden uit (veilig vanuit audio- én UI-thread).
    SplitSettings getSettings() const noexcept;
    float getBinWidthHz() const noexcept { return binWidthHz.load(); }

    juce::AudioProcessorValueTreeState apvts;

    static constexpr float minStepHz = 1.0f, maxStepHz = 5000.0f, minStepSemitones = 0.1f;

private:
    std::atomic<float>* modeParam      = nullptr;
    std::atomic<float>* semiCoarse     = nullptr;
    std::atomic<float>* semiFine       = nullptr;
    std::atomic<float>* hzCoarse       = nullptr;
    std::atomic<float>* hzFine         = nullptr;
    std::atomic<float>* widthParam     = nullptr;
    std::atomic<float>* swapParam      = nullptr;
    std::atomic<float>* outputParam    = nullptr;

    SpectralSplitter splitter;
    juce::AudioBuffer<float> monoBuffer;
    juce::SmoothedValue<float> outputGain;
    std::atomic<float> binWidthHz { 5.86f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SplitterProcessor)
};
