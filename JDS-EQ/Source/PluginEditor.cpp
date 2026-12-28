#include "PluginEditor.h"
#include <cmath>

namespace
{
    const juce::Colour goldTop    (0xffEBCB74);
    const juce::Colour goldBottom (0xffB8860B);
    const juce::Colour panelColour (0xff2B2B2E);
    const juce::Colour panelEdge  (0xffF5DB8C);
    const juce::Colour redBand    (0xffD33A2C);
    const juce::Colour greenBand  (0xff3CA655);
    const juce::Colour blueBand   (0xff2F7FD6);
    const juce::Colour greyBand   (0xffA0A0A6);
}

//==============================================================================
// Perillas y botones

void KnobLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float startAngle, float endAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const auto centre = bounds.getCentre();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
    const float angle = startAngle + pos * (endAngle - startAngle);

    // Pista de fondo
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.strokePath (track, juce::PathStrokeType (3.5f));

    // Arco de valor (color de la banda)
    juce::Path value;
    value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
    g.setColour (accent);
    g.strokePath (value, juce::PathStrokeType (3.5f));

    // Cuerpo de la perilla
    const float capR = radius * 0.72f;
    juce::ColourGradient grad (juce::Colour (0xff606066), centre.x, centre.y - capR,
                               juce::Colour (0xff17171A), centre.x, centre.y + capR, false);
    g.setGradientFill (grad);
    g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
    g.setColour (juce::Colours::black);
    g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.2f);

    // Indicador
    juce::Line<float> pointer (centre.x + std::sin (angle) * capR * 0.25f,
                               centre.y - std::cos (angle) * capR * 0.25f,
                               centre.x + std::sin (angle) * capR * 0.9f,
                               centre.y - std::cos (angle) * capR * 0.9f);
    g.setColour (juce::Colours::white);
    g.drawLine (pointer, 2.5f);
}

void KnobLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                            bool isMouseOver, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();

    g.setColour (on ? juce::Colour (0xffF2D27A)
                    : (isMouseOver ? juce::Colour (0xff3A3A3E) : juce::Colour (0xff2A2A2E)));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void KnobLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? juce::Colours::black : juce::Colours::lightgrey);
    g.setFont (juce::Font (11.0f, juce::Font::bold));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

//==============================================================================
// Editor

JDSEQEditor::JDSEQEditor (JDSEQProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&laf);
    setSize (640, 730);

    // FILTROS
    addKnob ("hpf_freq", "HPF", 100, 100, greyBand);
    addKnob ("lpf_freq", "LPF", 240, 100, greyBand);

    // HF
    addKnob ("hf_gain", "HF GAIN", 80, 242, redBand);
    addKnob ("hf_freq", "HF FREQ", 180, 242, redBand);
    addToggle ("hf_bell", "BELL", { 238, 231, 64, 22 });

    // HMF
    addKnob ("hmf_gain", "HMF GAIN", 80, 372, greenBand);
    addKnob ("hmf_freq", "HMF FREQ", 180, 372, greenBand);
    addKnob ("hmf_q", "HMF Q", 270, 372, greenBand);

    // LMF
    addKnob ("lmf_gain", "LMF GAIN", 80, 502, blueBand);
    addKnob ("lmf_freq", "LMF FREQ", 180, 502, blueBand);
    addKnob ("lmf_q", "LMF Q", 270, 502, blueBand);

    // LF
    addKnob ("lf_gain", "LF GAIN", 80, 632, blueBand);
    addKnob ("lf_freq", "LF FREQ", 180, 632, blueBand);
    addToggle ("lf_bell", "BELL", { 238, 621, 64, 22 });

    // COMPRESIÓN
    addKnob ("comp_threshold", "THRESH", 390, 115, greyBand);
    addKnob ("comp_ratio", "RATIO", 480, 115, greyBand);
    addKnob ("comp_release", "RELEASE", 570, 115, greyBand);
    addToggle ("comp_on", "COMP", { 358, 200, 64, 22 });

    // GATE / EXPANSIÓN
    addKnob ("gate_threshold", "GATE THR", 390, 350, greenBand);
    addKnob ("gate_range", "RANGE", 480, 350, greenBand);
    addToggle ("gate_on", "GATE", { 538, 339, 64, 22 });

    // ROUTING (bypass de EQ y dinámica)
    addToggle ("eq_in", "EQ IN", { 358, 432, 120, 26 });
    addToggle ("dyn_in", "DYN IN", { 490, 432, 120, 26 });

    // GANANCIA
    addKnob ("input_gain", "INPUT", 400, 560, greyBand);
    addKnob ("output_gain", "OUTPUT", 510, 560, greyBand);
    addToggle ("phase", "PHASE", { 358, 630, 80, 24 });
    addToggle ("analog", "ANALOG", { 448, 630, 80, 24 });

    startTimerHz (30);
}

JDSEQEditor::~JDSEQEditor()
{
    setLookAndFeel (nullptr);
}

void JDSEQEditor::addKnob (const juce::String& paramID, const juce::String& caption,
                           int cx, int cy, juce::Colour accent)
{
    auto s = std::make_unique<juce::Slider> (juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox);
    s->setColour (juce::Slider::rotarySliderFillColourId, accent);
    s->setBounds (cx - 32, cy - 32, 64, 64);
    addAndMakeVisible (*s);

    auto l = std::make_unique<juce::Label> ({}, caption);
    l->setJustificationType (juce::Justification::centred);
    l->setFont (juce::Font (10.5f, juce::Font::bold));
    l->setColour (juce::Label::textColourId, juce::Colours::black);
    l->setBounds (cx - 45, cy + 34, 90, 14);
    addAndMakeVisible (*l);

    sliderAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramID, *s));

    sliders.push_back (std::move (s));
    labels.push_back (std::move (l));
}

void JDSEQEditor::addToggle (const juce::String& paramID, const juce::String& caption,
                             juce::Rectangle<int> bounds)
{
    auto b = std::make_unique<juce::TextButton> (caption);
    b->setClickingTogglesState (true);
    b->setBounds (bounds);
    addAndMakeVisible (*b);

    buttonAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, paramID, *b));

    buttons.push_back (std::move (b));
}

void JDSEQEditor::paint (juce::Graphics& g)
{
    // Fondo dorado
    juce::ColourGradient bg (goldTop, 0.0f, 0.0f, goldBottom, 0.0f, (float) getHeight(), false);
    g.setGradientFill (bg);
    g.fillAll();

    // Título
    g.setColour (juce::Colours::black);
    g.setFont (juce::Font (24.0f, juce::Font::bold));
    g.drawText ("JDS EQ", 16, 8, 300, 30, juce::Justification::left);
    g.setFont (juce::Font (11.0f));
    g.drawText ("Channel strip de 4 bandas - VST3 - Windows", 16, 34, 400, 14,
                juce::Justification::left);

    // Paneles
    auto panel = [&g] (juce::Rectangle<int> r, const juce::String& title)
    {
        g.setColour (panelColour);
        g.fillRoundedRectangle (r.toFloat(), 8.0f);
        g.setColour (panelEdge);
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 8.0f, 1.5f);
        g.setFont (juce::Font (12.0f, juce::Font::bold));
        g.drawText (title, r.getX() + 10, r.getY() + 4, r.getWidth() - 20, 16,
                    juce::Justification::left);
    };

    panel ({ 14, 50, 316, 120 },  "FILTERS");
    panel ({ 14, 180, 316, 120 }, "HF");
    panel ({ 14, 310, 316, 120 }, "HMF");
    panel ({ 14, 440, 316, 120 }, "LMF");
    panel ({ 14, 570, 316, 120 }, "LF");

    panel ({ 344, 50, 282, 220 }, "COMPRESS");
    panel ({ 344, 280, 282, 120 }, "GATE / EXPAND");
    panel ({ 344, 410, 282, 50 }, "ROUTING");
    panel ({ 344, 470, 282, 220 }, "GAIN");

    // Medidores de entrada y salida
    auto drawMeter = [&g] (float x, float db)
    {
        const float top = 495.0f, h = 185.0f;
        g.setColour (juce::Colours::black);
        g.fillRect (juce::Rectangle<float> (x, top, 14.0f, h));

        const float n = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        const auto colour = db > -3.0f ? juce::Colour (0xffD33A2C)
                          : (db > -12.0f ? juce::Colour (0xffE8C230) : juce::Colour (0xff3CC45A));
        g.setColour (colour);
        g.fillRect (juce::Rectangle<float> (x, top + h * (1.0f - n), 14.0f, h * n));
    };

    drawMeter (556.0f, processor.inPeakDb.load());
    drawMeter (578.0f, processor.outPeakDb.load());

    g.setColour (juce::Colours::black);
    g.setFont (juce::Font (10.0f, juce::Font::bold));
    g.drawText ("IN", 550, 682, 26, 12, juce::Justification::centred);
    g.drawText ("OUT", 572, 682, 26, 12, juce::Justification::centred);
    g.drawText ("GR " + juce::String (processor.grDb.load(), 1) + " dB",
                344, 682, 200, 12, juce::Justification::left);
}
