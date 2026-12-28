#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// Estilo visual de perillas y botones
class KnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool isMouseOver, bool isButtonDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

class JDSEQEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit JDSEQEditor (JDSEQProcessor&);
    ~JDSEQEditor() override;

    void paint (juce::Graphics&) override;
    void timerCallback() override { repaint (meterArea); }

private:
    JDSEQProcessor& processor;
    KnobLookAndFeel laf;                       // antes que los componentes
    juce::Rectangle<int> meterArea { 550, 495, 60, 185 };

    void addKnob (const juce::String& paramID, const juce::String& caption,
                  int centreX, int centreY, juce::Colour accent);
    void addToggle (const juce::String& paramID, const juce::String& caption,
                    juce::Rectangle<int> bounds);

    std::vector<std::unique_ptr<juce::Slider>> sliders;
    std::vector<std::unique_ptr<juce::Label>> labels;
    std::vector<std::unique_ptr<juce::TextButton>> buttons;
    // Los attachments van al final para destruirse primero
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JDSEQEditor)
};
