#pragma once

#include "PluginProcessor.h"

namespace WagitaColours
{
    // Huisstijl van www.wagita.com
    const juce::Colour dark    { 0xff111111 };  // achtergrond (--dark)
    const juce::Colour panel   { 0xff1a1a1a };  // vlakken
    const juce::Colour black   { 0xff000000 };  // footer
    const juce::Colour white   { 0xffffffff };  // tekst (--primary)
    const juce::Colour gold    { 0xffc0a16b };  // accent (--accent)
    const juce::Colour muted   { 0xff8a8a8a };  // secundaire tekst
    const juce::Colour dusk    { 0xff8ea4bc };  // schemerblauw uit de albumhoes "Fragments of Why"
}

class WagitaLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    WagitaLookAndFeel();

    static juce::Font serif (float height);   // Playfair Display
    static juce::Font sans (float height);    // Open Sans

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float startAngle, float endAngle, juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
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
    WagitaLookAndFeel lookAndFeel;

    SpectrumMap map;
    juce::ComboBox modeBox;
    juce::TextButton swapButton { juce::String::fromUTF8 ("L ⇄ R") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> swapAttachment;

    Knob semiCoarse, semiFine, hzCoarse, hzFine, width, output;

    SplitSettings lastSettings;
    float lastBinWidth = 0.0f;
    bool firstUpdate = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SplitterEditor)
};
