#include "PluginEditor.h"
#include "BinaryData.h"

using namespace WagitaColours;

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

    juce::Typeface::Ptr playfair()
    {
        static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::PlayfairDisplay_ttf,
                                                                  (size_t) BinaryData::PlayfairDisplay_ttfSize);
        return tf;
    }

    juce::Typeface::Ptr openSans()
    {
        static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::OpenSans_ttf,
                                                                  (size_t) BinaryData::OpenSans_ttfSize);
        return tf;
    }

    // Tekst in hoofdletters met extra letterafstand, zoals op de website.
    juce::Font spaced (juce::Font f, float kerning) { return f.withExtraKerningFactor (kerning); }
}

//==============================================================================
WagitaLookAndFeel::WagitaLookAndFeel()
{
    setDefaultSansSerifTypeface (openSans());

    setColour (juce::ResizableWindow::backgroundColourId, dark);
    setColour (juce::Slider::textBoxTextColourId, white);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, gold.withAlpha (0.4f));
    setColour (juce::Label::textColourId, white);
    setColour (juce::TextEditor::textColourId, white);
    setColour (juce::TextEditor::highlightColourId, gold.withAlpha (0.4f));
    setColour (juce::CaretComponent::caretColourId, gold);

    setColour (juce::ComboBox::backgroundColourId, dark);
    setColour (juce::ComboBox::outlineColourId, white);
    setColour (juce::ComboBox::textColourId, white);
    setColour (juce::ComboBox::arrowColourId, gold);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, white);
    setColour (juce::PopupMenu::highlightedTextColourId, dark);

    setColour (juce::TextButton::buttonColourId, dark);
    setColour (juce::TextButton::buttonOnColourId, white);
    setColour (juce::TextButton::textColourOffId, white);
    setColour (juce::TextButton::textColourOnId, dark);
}

juce::Font WagitaLookAndFeel::serif (float height) { return juce::Font (juce::FontOptions (playfair()).withHeight (height)); }
juce::Font WagitaLookAndFeel::sans (float height)  { return juce::Font (juce::FontOptions (openSans()).withHeight (height)); }

void WagitaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float startAngle, float endAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (8.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const float arcWidth = juce::jmax (2.0f, radius * 0.045f);
    const float arcRadius = radius - arcWidth;

    // Dunne, rustige boog: grijs spoor, gouden waarde
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff2c2c2c));
    g.strokePath (track, juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, angle, true);
    g.setColour (gold);
    g.strokePath (value, juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

    // Knopkap: plat, donker, met een haarlijn
    const float capRadius = radius * 0.74f;
    const auto cap = juce::Rectangle<float> (capRadius * 2.0f, capRadius * 2.0f).withCentre (centre);
    g.setColour (panel);
    g.fillEllipse (cap);
    g.setColour (juce::Colour (0xff333333));
    g.drawEllipse (cap, 1.0f);

    // Wijzer: dunne witte lijn
    juce::Path pointer;
    const float pw = juce::jmax (1.5f, capRadius * 0.05f);
    pointer.addRectangle (-pw * 0.5f, -capRadius * 0.92f, pw, capRadius * 0.42f);
    g.setColour (white);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

juce::Label* WagitaLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (slider);
    l->setFont (sans (13.0f));
    l->setColour (juce::Label::textColourId, white.withAlpha (0.85f));
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    return l;
}

// Knoppen zoals ".btn" op de site: vierkant, witte rand; aan/hover = wit gevuld.
void WagitaLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                              bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool filled = b.getToggleState() || down;
    if (filled)
    {
        g.setColour (white);
        g.fillRect (r);
    }
    else if (highlighted)
    {
        g.setColour (white.withAlpha (0.08f));
        g.fillRect (r);
    }
    g.setColour (white);
    g.drawRect (r, 1.5f);
}

void WagitaLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down)
{
    const bool filled = b.getToggleState() || down;
    g.setColour (filled ? dark : white);
    g.setFont (spaced (sans ((float) b.getHeight() * 0.45f), 0.08f));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

void WagitaLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                      int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (1.0f);
    g.setColour (dark);
    g.fillRect (r);
    g.setColour (box.isMouseOver (true) ? gold : white);
    g.drawRect (r, 1.5f);

    // Klein gouden pijltje
    const float s = (float) height * 0.16f;
    const float cx = (float) width - (float) height * 0.5f, cy = (float) height * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath (cx - s, cy - s * 0.5f);
    arrow.lineTo (cx, cy + s * 0.5f);
    arrow.lineTo (cx + s, cy - s * 0.5f);
    g.setColour (gold);
    g.strokePath (arrow, juce::PathStrokeType (1.5f));
}

juce::Font WagitaLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    return sans ((float) box.getHeight() * 0.5f);
}

void WagitaLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (box.getHeight() / 2, 0, box.getWidth() - box.getHeight(), box.getHeight());
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centred);
}

juce::Font WagitaLookAndFeel::getPopupMenuFont()
{
    return sans (15.0f);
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

    g.setColour (panel);
    g.fillRect (plot);

    auto top = plot.withHeight (plot.getHeight() * 0.5f).reduced (0.0f, 3.0f);
    auto bottom = plot.withTrimmedTop (plot.getHeight() * 0.5f).reduced (0.0f, 3.0f);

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

        g.setColour (gold.withAlpha (0.06f + 0.94f * left));
        g.fillRect ((float) x, top.getY(), 1.0f, top.getHeight());
        g.setColour (dusk.withAlpha (0.06f + 0.94f * right));
        g.fillRect ((float) x, bottom.getY(), 1.0f, bottom.getHeight());
    }

    // Laan-labels
    g.setFont (WagitaLookAndFeel::sans (13.0f));
    g.setColour (gold);
    g.drawText ("L", area.withWidth (laneLabelW).withY (top.getY()).withHeight (top.getHeight()), juce::Justification::centred);
    g.setColour (dusk);
    g.drawText ("R", area.withWidth (laneLabelW).withY (bottom.getY()).withHeight (bottom.getHeight()), juce::Justification::centred);

    // Frequentie-as
    g.setFont (WagitaLookAndFeel::sans (11.0f));
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        const float x = freqToX (f, plot);
        g.setColour (white.withAlpha (0.12f));
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        g.setColour (muted);
        const auto txt = f >= 1000.0f ? juce::String (f / 1000.0f, 0) + "k" : juce::String ((int) f);
        g.drawText (txt, juce::Rectangle<float> (x - 20.0f, plot.getBottom() + 2.0f, 40.0f, labelH - 2.0f),
                    juce::Justification::centredTop);
    }
}

//==============================================================================
SplitterEditor::SplitterEditor (SplitterProcessor& p) : AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (map);

    modeBox.addItemList ({ "Halve tonen", "Hz" }, 1);
    addAndMakeVisible (modeBox);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "mode", modeBox);

    swapButton.setClickingTogglesState (true);
    swapButton.setTooltip ("Wissel welke banden links en welke rechts klinken");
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
    k.label.setColour (juce::Label::textColourId, gold);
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

    g.fillAll (dark);

    // Header: woordmerk zoals op de site (Playfair Display, hoofdletters, ruime letterafstand)
    g.setColour (white);
    g.setFont (spaced (WagitaLookAndFeel::serif (44.0f * s), 0.12f));
    g.drawText ("WAGITA", scaled (24, 18, 400, 54), juce::Justification::bottomLeft);

    g.setColour (gold);
    g.setFont (spaced (WagitaLookAndFeel::sans (13.0f * s), 0.35f));
    g.drawText ("SPLITTER", scaled (27, 72, 300, 20), juce::Justification::topLeft);

    g.setColour (muted);
    g.setFont (WagitaLookAndFeel::sans (13.0f * s));
    g.drawText (juce::String::fromUTF8 ("mono → stereo  ·  frequenties om en om links / rechts"),
                scaled (360, 54, 376, 20), juce::Justification::bottomRight);

    g.setColour (gold.withAlpha (0.5f));
    g.fillRect (scaled (24, 104, 712, 1).toFloat().withHeight (juce::jmax (1.0f, s)));

    // Stapgrootte-paneel
    g.setColour (gold);
    g.setFont (spaced (WagitaLookAndFeel::sans (12.5f * s), 0.2f));
    g.drawText ("STAPGROOTTE", scaled (24, 238, 200, 20), juce::Justification::centred);

    g.setColour (white);
    g.setFont (WagitaLookAndFeel::serif (28.0f * s));
    g.drawFittedText (stepText(), scaled (24, 300, 200, 42), juce::Justification::centred, 1);

    g.setColour (white.withAlpha (0.12f));
    g.fillRect (scaled (236, 238, 1, 214).toFloat().withWidth (juce::jmax (1.0f, s)));

    // Voetregel zoals de footer van de site
    g.setColour (black);
    g.fillRect (scaled (0, 458, 760, 22));
    g.setColour (muted);
    g.setFont (WagitaLookAndFeel::sans (11.0f * s));
    g.drawText ("www.wagita.com", scaled (0, 458, 760, 22), juce::Justification::centred);
}

void SplitterEditor::resized()
{
    const float s = (float) getWidth() / designWidth;

    map.setBounds (scaled (24, 118, 712, 100));
    modeBox.setBounds (scaled (44, 264, 160, 30));
    swapButton.setBounds (scaled (44, 360, 160, 32));

    const auto placeKnob = [&] (Knob& k, int column)
    {
        const float colW = 122.0f, x = 248.0f + (float) column * colW;
        k.label.setFont (juce::Font (WagitaLookAndFeel::sans (12.5f * s)).withExtraKerningFactor (0.2f));
        k.label.setBounds (scaled (x, 236, colW, 22));
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, (int) (100.0f * s), (int) (22.0f * s));
        k.slider.setBounds (scaled (x + 6, 262, colW - 12, 186));
    };

    placeKnob (semiCoarse, 0);
    placeKnob (hzCoarse, 0);
    placeKnob (semiFine, 1);
    placeKnob (hzFine, 1);
    placeKnob (width, 2);
    placeKnob (output, 3);
}
