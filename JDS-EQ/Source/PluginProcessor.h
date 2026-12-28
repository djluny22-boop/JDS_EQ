#pragma once

#include <JuceHeader.h>

class JDSEQProcessor : public juce::AudioProcessor
{
public:
    JDSEQProcessor();
    ~JDSEQProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "JDS EQ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Medidores que lee el editor (dB)
    std::atomic<float> inPeakDb { -120.0f }, outPeakDb { -120.0f }, grDb { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateFilters();
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    using Filter = juce::dsp::IIR::Filter<float>;
    using Band = juce::dsp::ProcessorDuplicator<Filter, juce::dsp::IIR::Coefficients<float>>;
    Band hpf, lpf, hfBand, hmfBand, lmfBand, lfBand;

    double currentSampleRate = 44100.0;
    float envDb = -120.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JDSEQProcessor)
};
