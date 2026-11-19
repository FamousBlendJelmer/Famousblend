#include "PluginEditor.h"
#include "BinaryData.h"

using namespace FamousBlendColours;

namespace
{
    constexpr float designWidth = 760.0f, designHeight = 480.0f;
    constexpr float minFreq = 20.0f, maxFreq = 20000.0f;

    float freqToX (float f, juce::Rectangle<float> r)
    {
        return r.getX() + r.getWidth() * std::log (f / minFreq) / std::log (maxFreq / minFreq);
    }

    float xToFreq (float x, juce::Rectangle<float> r)
    {
        return minFreq * std::pow (maxFreq / minFreq, (x - r.getX()) / r.getWidth());
    }
}

//==============================================================================
FamousBlendLookAndFeel::FamousBlendLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, paper);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, amber.withAlpha (0.4f));
    setColour (juce::Label::textColourId, paper);
    setColour (juce::TextEditor::textColourId, paper);
    setColour (juce::TextEditor::highlightColourId, amber.withAlpha (0.4f));
    setColour (juce::CaretComponent::caretColourId, amberHi);

    setColour (juce::ComboBox::backgroundColourId, espresso);
    setColour (juce::ComboBox::outlineColourId, messing);
    setColour (juce::ComboBox::textColourId, paper);
    setColour (juce::ComboBox::arrowColourId, amberHi);
    setColour (juce::PopupMenu::backgroundColourId, espresso);
    setColour (juce::PopupMenu::textColourId, paper);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, amber);
    setColour (juce::PopupMenu::highlightedTextColourId, espresso);

    setColour (juce::TextButton::buttonColourId, espresso);
    setColour (juce::TextButton::buttonOnColourId, gloed);
    setColour (juce::TextButton::textColourOffId, paper);
    setColour (juce::TextButton::textColourOnId, paper);
}

void FamousBlendLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                               float sliderPos, float startAngle, float endAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const float arcWidth = juce::jmax (3.0f, radius * 0.09f);
    const float arcRadius = radius - arcWidth * 0.5f;

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour (espresso.brighter (0.35f));
    g.strokePath (track, juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, angle, true);
    g.setGradientFill (juce::ColourGradient (amberHi, centre.x - radius, centre.y + radius,
                                             gloed, centre.x + radius, centre.y - radius, false));
    g.strokePath (value, juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float capRadius = radius * 0.72f;
    const auto cap = juce::Rectangle<float> (capRadius * 2.0f, capRadius * 2.0f).withCentre (centre);
    g.setGradientFill (juce::ColourGradient (espresso2.brighter (0.25f), cap.getX(), cap.getY(),
                                             espresso, cap.getRight(), cap.getBottom(), false));
    g.fillEllipse (cap);
    g.setColour (messing.withAlpha (0.8f));
    g.drawEllipse (cap, 1.2f);

    juce::Path pointer;
    const float pw = juce::jmax (2.0f, capRadius * 0.1f);
    pointer.addRoundedRectangle (-pw * 0.5f, -capRadius * 0.9f, pw, capRadius * 0.45f, pw * 0.5f);
    g.setColour (paper);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

juce::Label* FamousBlendLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (slider);
    l->setFont (juce::FontOptions (13.0f));
    l->setColour (juce::Label::textColourId, paper.withAlpha (0.85f));
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    return l;
}

//==============================================================================
void SpectrumMap::setState (const SplitSettings& s, float binWidth)
{
    settings = s;
    binWidthHz = binWidth;
    repaint();
}

void SpectrumMap::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const float labelH = juce::jmin (18.0f, area.getHeight() * 0.2f);
    const float laneLabelW = 22.0f;
    auto plot = area.withTrimmedBottom (labelH).withTrimmedLeft (laneLabelW);

    g.setColour (espresso.darker (0.3f));
    g.fillRoundedRectangle (plot, 4.0f);

    auto top = plot.withHeight (plot.getHeight() * 0.5f).reduced (0.0f, 2.0f);
    auto bottom = plot.withTrimmedTop (plot.getHeight() * 0.5f).reduced (0.0f, 2.0f);

    // Per pixelkolom: welk deel van de frequenties gaat naar links / rechts?
    const int x0 = (int) plot.getX(), x1 = (int) plot.getRight();
    for (int x = x0; x < x1; ++x)
    {
        const float fLo = xToFreq ((float) x, plot), fHi = xToFreq ((float) x + 1.0f, plot);
        constexpr int n = 12;
        float left = 0.0f, right = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float f = fLo + (fHi - fLo) * ((float) i + 0.5f) / (float) n;
            const float p = SpectralSplitter::pan (f, binWidthHz, settings);
            left  += juce::jmax (0.0f, p);
            right += juce::jmax (0.0f, -p);
        }
        left /= (float) n;
        right /= (float) n;

        g.setColour (amberHi.withAlpha (0.12f + 0.88f * left));
        g.fillRect ((float) x, top.getY(), 1.0f, top.getHeight());
        g.setColour (gloed.brighter (0.15f).withAlpha (0.12f + 0.88f * right));
        g.fillRect ((float) x, bottom.getY(), 1.0f, bottom.getHeight());
    }

    // Laan-labels
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.setColour (amberHi);
    g.drawText ("L", area.withWidth (laneLabelW).withY (top.getY()).withHeight (top.getHeight()), juce::Justification::centred);
    g.setColour (gloed.brighter (0.3f));
    g.drawText ("R", area.withWidth (laneLabelW).withY (bottom.getY()).withHeight (bottom.getHeight()), juce::Justification::centred);

    // Frequentie-as
    g.setFont (juce::FontOptions (11.0f));
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        const float x = freqToX (f, plot);
        g.setColour (paper.withAlpha (0.18f));
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        g.setColour (paper.withAlpha (0.6f));
        const auto txt = f >= 1000.0f ? juce::String (f / 1000.0f, 0) + "k" : juce::String ((int) f);
        g.drawText (txt, juce::Rectangle<float> (x - 20.0f, plot.getBottom() + 2.0f, 40.0f, labelH - 2.0f),
                    juce::Justification::centredTop);
    }
}

//==============================================================================
SplitterEditor::SplitterEditor (SplitterProcessor& p) : AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    logo = juce::ImageCache::getFromMemory (BinaryData::logocreamsmall_png, BinaryData::logocreamsmall_pngSize);

    addAndMakeVisible (map);

    modeBox.addItemList ({ "Halve tonen", "Hz" }, 1);
    modeBox.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modeBox);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "mode", modeBox);

    swapButton.setClickingTogglesState (true);
    addAndMakeVisible (swapButton);
    swapAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "swap", swapButton);

    setupKnob (semiCoarse, "semiCoarse", "GROF");
    setupKnob (semiFine,   "semiFine",   "FIJN");
    setupKnob (hzCoarse,   "hzCoarse",   "GROF");
    setupKnob (hzFine,     "hzFine",     "FIJN");
    setupKnob (width,      "width",      "BREEDTE");
    setupKnob (output,     "output",     "OUTPUT");

    setResizable (true, true);
    setResizeLimits (570, 360, 1140, 720);
    getConstrainer()->setFixedAspectRatio (designWidth / designHeight);
    setSize ((int) designWidth, (int) designHeight);

    timerCallback();
    startTimerHz (30);
}

SplitterEditor::~SplitterEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SplitterEditor::setupKnob (Knob& k, const juce::String& paramId, const juce::String& name)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    k.slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    addAndMakeVisible (k.slider);

    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, amberHi);
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, paramId, k.slider);

    // Dubbelklik zet de knop terug naar de standaardwaarde.
    if (auto* param = processor.apvts.getParameter (paramId))
        k.slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void SplitterEditor::updateModeVisibility()
{
    const bool hz = lastSettings.mode == SplitSettings::Mode::hertz;
    for (auto* k : { &hzCoarse, &hzFine })
    {
        k->slider.setVisible (hz);
        k->label.setVisible (hz);
    }
    for (auto* k : { &semiCoarse, &semiFine })
    {
        k->slider.setVisible (! hz);
        k->label.setVisible (! hz);
    }
}

void SplitterEditor::timerCallback()
{
    const auto s = processor.getSettings();
    const float bw = processor.getBinWidthHz();

    if (firstUpdate || s != lastSettings || ! juce::exactlyEqual (bw, lastBinWidth))
    {
        const bool modeChanged = firstUpdate || s.mode != lastSettings.mode;
        lastSettings = s;
        lastBinWidth = bw;
        firstUpdate = false;

        map.setState (s, bw);
        if (modeChanged)
            updateModeVisibility();
        repaint (scaled (24, 236, 200, 110));
    }
}

juce::String SplitterEditor::stepText() const
{
    if (lastSettings.mode == SplitSettings::Mode::hertz)
        return juce::String (juce::roundToInt (lastSettings.stepHz)) + " Hz";

    const float st = lastSettings.stepSemitones;
    const bool whole = std::abs (st - std::round (st)) < 0.001f;
    auto num = whole ? juce::String (juce::roundToInt (st)) : juce::String (st, 2).replaceCharacter ('.', ',');
    return num + (whole && juce::roundToInt (st) == 1 ? " halve toon" : " halve tonen");
}

juce::Rectangle<int> SplitterEditor::scaled (float x, float y, float w, float h) const
{
    const float s = (float) getWidth() / designWidth;
    return juce::Rectangle<float> (x * s, y * s, w * s, h * s).toNearestInt();
}

void SplitterEditor::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    const float s = area.getWidth() / designWidth;

    g.setGradientFill (juce::ColourGradient (espresso2, area.getCentreX(), 0.0f,
                                             espresso, area.getCentreX(), area.getBottom(), false));
    g.fillAll();

    // Header
    auto header = scaled (24, 12, 712, 86).toFloat();
    if (logo.isValid())
    {
        const auto logoArea = header.removeFromLeft (header.getHeight() * (float) logo.getWidth() / (float) logo.getHeight());
        g.drawImage (logo, logoArea, juce::RectanglePlacement::centred);
        header.removeFromLeft (16.0f * s);
    }
    g.setColour (paper);
    g.setFont (juce::FontOptions (34.0f * s, juce::Font::bold));
    g.drawText ("SPLITTER", header.removeFromTop (header.getHeight() * 0.6f), juce::Justification::bottomLeft);
    g.setColour (amber);
    g.setFont (juce::FontOptions (14.0f * s));
    g.drawText (juce::String::fromUTF8 ("Famous Blend  ·  mono → stereo, frequenties om en om links / rechts"),
                header, juce::Justification::topLeft);

    g.setColour (messing.withAlpha (0.6f));
    g.drawHorizontalLine ((int) (106.0f * s), 24.0f * s, area.getRight() - 24.0f * s);

    // Stapgrootte-paneel
    g.setColour (amberHi);
    g.setFont (juce::FontOptions (14.0f * s, juce::Font::bold));
    g.drawText ("STAPGROOTTE", scaled (24, 236, 200, 20), juce::Justification::centred);

    g.setColour (paper);
    g.setFont (juce::FontOptions (26.0f * s, juce::Font::bold));
    g.drawFittedText (stepText(), scaled (24, 300, 200, 40), juce::Justification::centred, 1);

    g.setColour (messing.withAlpha (0.35f));
    g.drawVerticalLine ((int) (236.0f * s), 236.0f * s, 460.0f * s);
}

void SplitterEditor::resized()
{
    const float s = (float) getWidth() / designWidth;

    map.setBounds (scaled (24, 118, 712, 100));
    modeBox.setBounds (scaled (44, 262, 160, 28));
    swapButton.setBounds (scaled (44, 360, 160, 30));

    const auto placeKnob = [&] (Knob& k, int column)
    {
        const float colW = 122.0f, x = 248.0f + (float) column * colW;
        k.label.setFont (juce::FontOptions (14.0f * s, juce::Font::bold));
        k.label.setBounds (scaled (x, 236, colW, 22));
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, (int) (100.0f * s), (int) (22.0f * s));
        k.slider.setBounds (scaled (x + 6, 262, colW - 12, 190));
    };

    placeKnob (semiCoarse, 0);
    placeKnob (hzCoarse, 0);
    placeKnob (semiFine, 1);
    placeKnob (hzFine, 1);
    placeKnob (width, 2);
    placeKnob (output, 3);
}
