#include "PluginProcessor.h"
#include "PluginEditor.h"

SaturadorAudioProcessor::SaturadorAudioProcessor()
    : AudioProcessor (BusesProperties()
                     .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                     .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR);
}

juce::AudioProcessorValueTreeState::ParameterLayout SaturadorAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Perilla superior: Verstärkung (Ganancia de válvula: 1x a 12x)
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("GAIN", "Verstarkung", 1.0f, 12.0f, 2.0f));
    
    // Perilla blanca izquierda: Level (Volumen de salida: 0.0 a 1.5)
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("LEVEL", "Level", 0.0f, 1.5f, 0.85f));

    // Nueva perilla Mix (Dry/Wet: 0% a 100%)
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("MIX", "Mix", 0.0f, 1.0f, 1.0f));

    // Selector agudos: 0 = Gerade (Off), 1 = 3 kHz
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("HI_CUT", "High Cut", juce::StringArray { "Gerade", "3 kHz" }, 0));

    // Selector graves: 0 = Gerade (Off), 1 = 80 Hz, 2 = 300 Hz, 3 = 80+300 Hz
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("LO_CUT", "Low Cut", juce::StringArray { "Gerade", "80 Hz", "300 Hz", "80+300 Hz" }, 0));

    // 5 Interruptores de palanca izquierdos
    params.push_back (std::make_unique<juce::AudioParameterBool> ("BYPASS", "Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("MIC_MODE", "Line / Mic", false));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("PAD", "Pad -20dB", false));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("PHASE", "180 Phase", false));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("AUTO_GAIN", "Auto Gain", true));

    return { params.begin(), params.end() };
}

void SaturadorAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    oversampling->initProcessing (samplesPerBlock);
    dryBuffer.setSize (getTotalNumOutputChannels(), samplesPerBlock);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = samplesPerBlock;
    spec.numChannels = getTotalNumOutputChannels();

    highPassFilter.prepare (spec);
    highPassFilter.reset();

    lowPassFilter.prepare (spec);
    lowPassFilter.reset();
}

bool SaturadorAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SaturadorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    bool isBypassed = *apvts.getRawParameterValue ("BYPASS") > 0.5f;
    if (isBypassed)
        return;

    float gain      = *apvts.getRawParameterValue ("GAIN");
    float level     = *apvts.getRawParameterValue ("LEVEL");
    float mix       = *apvts.getRawParameterValue ("MIX");
    int hiCutIdx    = static_cast<int> (*apvts.getRawParameterValue ("HI_CUT"));
    int loCutIdx    = static_cast<int> (*apvts.getRawParameterValue ("LO_CUT"));
    bool isMic      = *apvts.getRawParameterValue ("MIC_MODE") > 0.5f;
    bool isPad      = *apvts.getRawParameterValue ("PAD") > 0.5f;
    bool isPhase    = *apvts.getRawParameterValue ("PHASE") > 0.5f;
    bool isAutoGain = *apvts.getRawParameterValue ("AUTO_GAIN") > 0.5f;

    // Guardar copia limpia (Dry) para la mezcla paralela
    int numSamples = buffer.getNumSamples();
    int numChannels = buffer.getNumChannels();
    dryBuffer.setSize (numChannels, numSamples, false, false, true);
    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    // 1. Etapa de entrada: PAD (-20dB) y modo MIC (+11dB)
    float inputTrim = (isPad ? 0.1f : 1.0f) * (isMic ? 3.5f : 1.0f);
    buffer.applyGain (inputTrim);

    // 2. Filtros históricos V76
    double sr = getSampleRate();
    float hpFreq = 20.0f;
    if (loCutIdx == 1) hpFreq = 80.0f;
    else if (loCutIdx == 2) hpFreq = 300.0f;
    else if (loCutIdx == 3) hpFreq = 400.0f;

    *highPassFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, hpFreq);

    float lpFreq = (hiCutIdx == 1) ? 3000.0f : 20000.0f;
    *lowPassFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, lpFreq);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);

    if (loCutIdx > 0)
        highPassFilter.process (context);

    // 3. Saturación valvular pentodo con Oversampling 4x
    auto osBlock = oversampling->processSamplesUp (block);
    for (size_t ch = 0; ch < osBlock.getNumChannels(); ++ch)
    {
        auto* data = osBlock.getChannelPointer (ch);
        for (size_t i = 0; i < osBlock.getNumSamples(); ++i)
        {
            float x = data[i] * gain;
            float asym = x + 0.15f * (x * x);
            float saturated = std::tanh (asym) - 0.12f * std::tanh (x * 0.5f);
            data[i] = saturated;
        }
    }
    oversampling->processSamplesDown (block);

    if (hiCutIdx > 0)
        lowPassFilter.process (context);

    // 4. Compensación automática de ganancia (Auto-Gain)
    if (isAutoGain)
    {
        float comp = 1.0f / std::pow (gain * (isMic ? 2.2f : 1.0f), 0.55f);
        buffer.applyGain (comp);
    }

    // 5. Mezcla Dry / Wet + Volumen de salida + Fase 180°
    float phaseSign = isPhase ? -1.0f : 1.0f;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* wetData = buffer.getWritePointer (ch);
        const auto* dryData = dryBuffer.getReadPointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            float blended = dryData[i] * (1.0f - mix) + wetData[i] * mix;
            wetData[i] = blended * level * phaseSign;
        }
    }
}

juce::AudioProcessorEditor* SaturadorAudioProcessor::createEditor()
{
    return new SaturadorAudioProcessorEditor (*this);
}

void SaturadorAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SaturadorAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SaturadorAudioProcessor();
}
