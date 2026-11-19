#include "PluginEditor.h"
#include "BinaryData.h"

using namespace FamousBlendColours;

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

    // Achtergrondboog
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour (espresso.brighter (0.35f));
    g.strokePath (track, juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Waardeboog in amber → gloed
    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, angle, true);
    g.setGradientFill (juce::ColourGradient (amberHi, centre.x - radius, centre.y + radius,
                                             gloed, centre.x + radius, centre.y - radius, false));
    g.strokePath (value, juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Knopkap
    const float capRadius = radius * 0.72f;
    const auto cap = juce::Rectangle<float> (capRadius * 2.0f, capRadius * 2.0f).withCentre (centre);
    g.setGradientFill (juce::ColourGradient (espresso2.brighter (0.25f), cap.getX(), cap.getY(),
                                             espresso, cap.getRight(), cap.getBottom(), false));
    g.fillEllipse (cap);
    g.setColour (messing.withAlpha (0.8f));
    g.drawEllipse (cap, 1.2f);

    // Wijzer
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
WarmthEditor::WarmthEditor (WarmthProcessor& p) : AudioProcessorEditor (p)
{
    setLookAndFeel (&lookAndFeel);
    logo = juce::ImageCache::getFromMemory (BinaryData::logocreamsmall_png, BinaryData::logocreamsmall_pngSize);

    setupKnob (knobs[0], "drive",  "DRIVE");
    setupKnob (knobs[1], "body",   "BODY");
    setupKnob (knobs[2], "air",    "AIR");
    setupKnob (knobs[3], "mix",    "MIX");
    setupKnob (knobs[4], "output", "OUTPUT");

    setResizable (true, true);
    setResizeLimits (560, 300, 1120, 600);
    getConstrainer()->setFixedAspectRatio (720.0 / 380.0);
    setSize (720, 380);
}

WarmthEditor::~WarmthEditor()
{
    setLookAndFeel (nullptr);
}

void WarmthEditor::setupKnob (Knob& k, const juce::String& paramId, const juce::String& name)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    k.slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    addAndMakeVisible (k.slider);

    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    k.label.setColour (juce::Label::textColourId, amberHi);
    addAndMakeVisible (k.label);

    auto& apvts = static_cast<WarmthProcessor*> (getAudioProcessor())->apvts;
    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, k.slider);

    // Dubbelklik zet de knop terug naar de standaardwaarde van díe parameter.
    if (auto* param = apvts.getParameter (paramId))
        k.slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void WarmthEditor::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    const float s = area.getWidth() / 720.0f;

    g.setGradientFill (juce::ColourGradient (espresso2, area.getCentreX(), 0.0f,
                                             espresso, area.getCentreX(), area.getBottom(), false));
    g.fillAll();

    // Header
    auto header = area.withHeight (110.0f * s).reduced (24.0f * s, 14.0f * s);
    if (logo.isValid())
    {
        const auto logoArea = header.removeFromLeft (header.getHeight() * (float) logo.getWidth() / (float) logo.getHeight());
        g.drawImage (logo, logoArea, juce::RectanglePlacement::centred);
        header.removeFromLeft (16.0f * s);
    }

    g.setColour (paper);
    g.setFont (juce::FontOptions (34.0f * s, juce::Font::bold));
    g.drawText ("WARMTH", header.removeFromTop (header.getHeight() * 0.6f), juce::Justification::bottomLeft);
    g.setColour (amber);
    g.setFont (juce::FontOptions (14.0f * s));
    g.drawText (juce::String::fromUTF8 ("Famous Blend  \u00b7  warme saturatie"), header, juce::Justification::topLeft);

    // Scheidingslijn in messing
    const float lineY = 116.0f * s;
    g.setColour (messing.withAlpha (0.6f));
    g.drawHorizontalLine ((int) lineY, 24.0f * s, area.getRight() - 24.0f * s);
}

void WarmthEditor::resized()
{
    const float s = (float) getWidth() / 720.0f;
    auto area = getLocalBounds().withTrimmedTop ((int) (130.0f * s)).reduced ((int) (20.0f * s), (int) (10.0f * s));
    const int w = area.getWidth() / (int) knobs.size();

    for (auto& k : knobs)
    {
        auto col = area.removeFromLeft (w);
        k.label.setFont (juce::FontOptions (14.0f * s, juce::Font::bold));
        k.label.setBounds (col.removeFromTop ((int) (24.0f * s)));
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, (int) (90.0f * s), (int) (22.0f * s));
        k.slider.setBounds (col.reduced ((int) (8.0f * s), 0));
    }
}
