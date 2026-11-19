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

class WarmthEditor final : public juce::AudioProcessorEditor
{
public:
    explicit WarmthEditor (WarmthProcessor&);
    ~WarmthEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setupKnob (Knob&, const juce::String& paramId, const juce::String& name);

    FamousBlendLookAndFeel lookAndFeel;
    juce::Image logo;
    std::array<Knob, 5> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WarmthEditor)
};
