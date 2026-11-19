#pragma once

#include "PluginProcessor.h"

namespace FamousBlendColours
{
    // Merkkleuren, gelijk aan de website (index.html)
    const juce::Colour espresso  { 0xff241509 };
    const juce::Colour espresso2 { 0xff332012 };
    const juce::Colour paper     { 0xffF3E7D3 };
    const juce::Colour amber     { 0xffB97A22 };
    const juce::Colour amberHi   { 0xffD79433 };
    const juce::Colour gloed     { 0xffA63224 };
    const juce::Colour messing   { 0xff9C7B3A };
}

class FamousBlendLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    FamousBlendLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float startAngle, float endAngle, juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

// Laat zien welke frequenties naar links en welke naar rechts gaan (20 Hz – 20 kHz, logaritmisch).
class SpectrumMap final : public juce::Component
{
public:
    void setState (const SplitSettings& s, float binWidth);
    void paint (juce::Graphics&) override;

private:
    SplitSettings settings;
    float binWidthHz = 5.86f;
};

class SplitterEditor final : public juce::AudioProcessorEditor,
                             private juce::Timer
{
public:
    explicit SplitterEditor (SplitterProcessor&);
    ~SplitterEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void timerCallback() override;
    void setupKnob (Knob&, const juce::String& paramId, const juce::String& name);
    void updateModeVisibility();
    juce::String stepText() const;
    juce::Rectangle<int> scaled (float x, float y, float w, float h) const;

    SplitterProcessor& processor;
    FamousBlendLookAndFeel lookAndFeel;
    juce::Image logo;

    SpectrumMap map;
    juce::ComboBox modeBox;
    juce::TextButton swapButton { juce::String::fromUTF8 ("L ⇄ R wisselen") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> swapAttachment;

    Knob semiCoarse, semiFine, hzCoarse, hzFine, width, output;

    SplitSettings lastSettings;
    float lastBinWidth = 0.0f;
    bool firstUpdate = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SplitterEditor)
};
