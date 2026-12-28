#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    using ParamPtr = std::unique_ptr<juce::RangedAudioParameter>;

    ParamPtr makeFloat (const char* id, const char* name, float lo, float hi, float def, float skew = 1.0f)
    {
        return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
                                                             juce::NormalisableRange<float> (lo, hi, 0.001f, skew),
                                                             def);
    }

    ParamPtr makeBool (const char* id, const char* name, bool def)
    {
        return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def);
    }

    float dbToGain (float db) { return juce::Decibels::decibelsToGain (db); }
}

JDSEQProcessor::JDSEQProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout JDSEQProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (makeFloat ("hpf_freq", "HPF Freq", 20.0f, 400.0f, 80.0f, 0.4f),
                makeFloat ("lpf_freq", "LPF Freq", 3000.0f, 22000.0f, 16000.0f, 0.4f),

                makeFloat ("hf_gain", "HF Gain", -16.0f, 16.0f, 0.0f),
                makeFloat ("hf_freq", "HF Freq", 1500.0f, 16000.0f, 8000.0f, 0.4f),
                makeBool  ("hf_bell", "HF Bell", true),

                makeFloat ("hmf_gain", "HMF Gain", -16.0f, 16.0f, 0.0f),
                makeFloat ("hmf_freq", "HMF Freq", 800.0f, 6000.0f, 2500.0f, 0.4f),
                makeFloat ("hmf_q", "HMF Q", 0.4f, 2.5f, 1.0f),

                makeFloat ("lmf_gain", "LMF Gain", -16.0f, 16.0f, 0.0f),
                makeFloat ("lmf_freq", "LMF Freq", 200.0f, 2500.0f, 800.0f, 0.4f),
                makeFloat ("lmf_q", "LMF Q", 0.4f, 2.5f, 1.0f),

                makeFloat ("lf_gain", "LF Gain", -16.0f, 16.0f, 0.0f),
                makeFloat ("lf_freq", "LF Freq", 30.0f, 300.0f, 100.0f, 0.4f),
                makeBool  ("lf_bell", "LF Bell", false),

                makeBool  ("eq_in", "EQ In", true),

                makeFloat ("comp_threshold", "Comp Threshold", -30.0f, 10.0f, -10.0f),
                makeFloat ("comp_ratio", "Comp Ratio", 1.0f, 10.0f, 2.0f, 0.5f),
                makeFloat ("comp_release", "Comp Release", 50.0f, 1000.0f, 300.0f, 0.5f),
                makeBool  ("comp_on", "Compress", false),

                makeFloat ("gate_threshold", "Gate Threshold", -60.0f, -10.0f, -40.0f),
                makeFloat ("gate_range", "Gate Range", 0.0f, 20.0f, 10.0f),
                makeBool  ("gate_on", "Gate", false),

                makeBool  ("dyn_in", "Dyn In", true),

                makeFloat ("input_gain", "Input", -18.0f, 18.0f, 0.0f),
                makeFloat ("output_gain", "Output", -18.0f, 18.0f, 0.0f),
                makeBool  ("phase", "Phase", false),
                makeBool  ("analog", "Analog", false));

    return layout;
}

void JDSEQProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec { sampleRate,
                                  (juce::uint32) samplesPerBlock,
                                  (juce::uint32) juce::jmax (1, getTotalNumOutputChannels()) };
    hpf.prepare (spec);
    lpf.prepare (spec);
    hfBand.prepare (spec);
    hmfBand.prepare (spec);
    lmfBand.prepare (spec);
    lfBand.prepare (spec);

    envDb = -120.0f;
    updateFilters();
}

void JDSEQProcessor::updateFilters()
{
    using C = juce::dsp::IIR::Coefficients<float>;
    const auto sr = (float) currentSampleRate;

    *hpf.state = *C::makeHighPass (sr, param ("hpf_freq"), 0.707f);
    *lpf.state = *C::makeLowPass  (sr, param ("lpf_freq"), 0.707f);

    // HF: campana o shelf
    const auto hfGain = dbToGain (param ("hf_gain"));
    *hfBand.state = param ("hf_bell") > 0.5f
                        ? *C::makePeakFilter (sr, param ("hf_freq"), 0.9f, hfGain)
                        : *C::makeHighShelf (sr, param ("hf_freq"), 0.7f, hfGain);

    // HMF y LMF: siempre campana con Q ajustable
    *hmfBand.state = *C::makePeakFilter (sr, param ("hmf_freq"), param ("hmf_q"),
                                         dbToGain (param ("hmf_gain")));
    *lmfBand.state = *C::makePeakFilter (sr, param ("lmf_freq"), param ("lmf_q"),
                                         dbToGain (param ("lmf_gain")));

    // LF: shelf o campana
    const auto lfGain = dbToGain (param ("lf_gain"));
    *lfBand.state = param ("lf_bell") > 0.5f
                        ? *C::makePeakFilter (sr, param ("lf_freq"), 0.9f, lfGain)
                        : *C::makeLowShelf (sr, param ("lf_freq"), 0.7f, lfGain);
}

void JDSEQProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int n = buffer.getNumSamples();
    if (numCh == 0 || n == 0)
        return;

    for (int ch = numCh; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, n);

    updateFilters();

    // ---- Entrada ----
    buffer.applyGain (dbToGain (param ("input_gain")));
    if (param ("phase") > 0.5f)
        buffer.applyGain (-1.0f);
    inPeakDb.store (juce::Decibels::gainToDecibels (buffer.getMagnitude (0, n), -120.0f));

    // ---- Ecualizador ----
    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) numCh, (size_t) n);

    if (param ("eq_in") > 0.5f)
    {
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        hpf.process (ctx);
        lpf.process (ctx);
        hfBand.process (ctx);
        hmfBand.process (ctx);
        lmfBand.process (ctx);
        lfBand.process (ctx);
    }

    // ---- Dinámica (compresor + expansor/gate, detección enlazada estéreo) ----
    if (param ("dyn_in") > 0.5f)
    {
        const bool compOn  = param ("comp_on") > 0.5f;
        const bool gateOn  = param ("gate_on") > 0.5f;
        const float thr      = param ("comp_threshold");
        const float ratio    = juce::jmax (1.0f, param ("comp_ratio"));
        const float gateThr  = param ("gate_threshold");
        const float gateRng  = param ("gate_range");
        const float sr       = (float) currentSampleRate;

        const float atkCoef = std::exp (-1.0f / (sr * 0.005f));
        const float relCoef = std::exp (-1.0f / (sr * param ("comp_release") * 0.001f));

        float* d[2] = { buffer.getWritePointer (0),
                        numCh > 1 ? buffer.getWritePointer (1) : nullptr };

        float lastGr = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            float peak = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
                peak = juce::jmax (peak, std::abs (d[ch][i]));

            const float lvl = juce::Decibels::gainToDecibels (peak, -120.0f);
            const float coef = lvl > envDb ? atkCoef : relCoef;
            envDb = coef * envDb + (1.0f - coef) * lvl;

            float gainDb = 0.0f;
            if (compOn && envDb > thr)
                gainDb -= (envDb - thr) * (1.0f - 1.0f / ratio);
            if (gateOn && envDb < gateThr)
                gainDb -= juce::jmin (gateRng, (gateThr - envDb) * 2.0f);

            lastGr = gainDb;
            const float g = dbToGain (gainDb);
            for (int ch = 0; ch < numCh; ++ch)
                d[ch][i] *= g;
        }
        grDb.store (lastGr);
    }
    else
    {
        grDb.store (0.0f);
    }

    // ---- Color analógico (saturación suave) ----
    if (param ("analog") > 0.5f)
    {
        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* p = buffer.getWritePointer (ch);
            for (int i = 0; i < n; ++i)
                p[i] = std::tanh (p[i] * 0.8f) * 1.25f;
        }
    }

    // ---- Salida ----
    buffer.applyGain (dbToGain (param ("output_gain")));
    outPeakDb.store (juce::Decibels::gainToDecibels (buffer.getMagnitude (0, n), -120.0f));
}

juce::AudioProcessorEditor* JDSEQProcessor::createEditor()
{
    return new JDSEQEditor (*this);
}

void JDSEQProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void JDSEQProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// Punto de entrada que usa JUCE para crear el plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JDSEQProcessor();
}
