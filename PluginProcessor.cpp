#include "PluginProcessor.h"
#include "PluginEditor.h"

SaturadorAudioProcessor::SaturadorAudioProcessor()
    : AudioProcessor (BusesProperties()
                     .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                     .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR);
    initPresets();
}

void SaturadorAudioProcessor::initPresets()
{
    presets = {
        // --- INIT ---
        { "INIT",      "01. Default Clean Preamp",     2,  0.85f, 1.00f, 0, 0, false, false, false, true },
        
        // --- VOCAL ---
        { "VOCAL",     "02. Rap Lead Presence",        5,  0.90f, 1.00f, 0, 1, false, false, false, true },
        { "VOCAL",     "03. R&B Silky Velvet Tube",    7,  0.88f, 0.70f, 0, 1, false, false, false, true },
        { "VOCAL",     "04. Aggressive Trap Adlib",    9,  0.85f, 0.85f, 0, 2, true,  true,  false, true },

        // --- BASS / 808 ---
        { "BASS/808",  "05. 808 Iron Transformer",     6,  0.92f, 1.00f, 0, 0, false, false, false, true },
        { "BASS/808",  "06. Sub Harmonic Growl",       9,  0.85f, 0.65f, 0, 0, true,  true,  false, true },

        // --- DRUMS ---
        { "DRUMS",     "07. Boom Bap Parallel Glue",   8,  0.90f, 0.45f, 0, 1, true,  true,  false, true },
        { "DRUMS",     "08. Crisp Trap Snare & Hats",  5,  0.88f, 0.80f, 0, 1, false, false, false, true },

        // --- KEYS / SYNTH ---
        { "KEYS",      "09. Vintage Rhodes Warmth",    4,  0.88f, 0.90f, 0, 1, false, false, false, true },
        { "KEYS",      "10. Analog Pad Saturation",    6,  0.86f, 0.75f, 0, 0, false, false, false, true },

        // --- MASTER / LO-FI ---
        { "MASTER",    "11. Master Bus Console Sheen", 2,  0.85f, 0.35f, 0, 0, false, false, false, true },
        { "LO-FI",     "12. 1958 German Radio Filter", 7,  0.95f, 1.00f, 1, 2, false, false, false, true }
    };
}

void SaturadorAudioProcessor::loadPreset (int index)
{
    if (index < 0 || index >= (int) presets.size())
        return;

    currentPresetIndex = index;
    const auto& p = presets[index];

    auto setParam = [this](const juce::String& id, float normVal)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (normVal);
    };

    setParam ("GAIN_STEP", p.gainStep / 11.0f);
    setParam ("LEVEL",     p.level / 1.5f);
    setParam ("MIX",       p.mix);
    setParam ("HI_CUT",    (float) p.hiCut);
    setParam ("LO_CUT",    p.loCut / 3.0f);
    setParam ("MIC_MODE",  p.micMode ? 1.0f : 0.0f);
    setParam ("PAD",       p.pad ? 1.0f : 0.0f);
    setParam ("PHASE",     p.phase ? 1.0f : 0.0f);
    setParam ("AUTO_GAIN", p.autoGain ? 1.0f : 0.0f);
    setParam ("BYPASS",    0.0f);
}

void SaturadorAudioProcessor::setCurrentProgram (int index) { loadPreset (index); }
const juce::String SaturadorAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < (int) presets.size())
        return presets[index].category + " - " + presets[index].name;
    return {};
}

juce::AudioProcessorValueTreeState::ParameterLayout SaturadorAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // 12 pasos exactos del Telefunken V76 original (+3 dB a +76 dB)
    juce::StringArray gainSteps { "+3 dB", "+9 dB", "+18 dB", "+24 dB", "+34 dB", "+40 dB",
                                  "+46 dB", "+52 dB", "+58 dB", "+64 dB", "+70 dB", "+76 dB" };
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("GAIN_STEP", "Verstarkung", gainSteps, 2));

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("LEVEL", "Level", 0.0f, 1.5f, 0.85f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("MIX", "Mix", 0.0f, 1.0f, 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> ("HI_CUT", "High Cut", juce::StringArray { "Gerade", "3 kHz" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("LO_CUT", "Low Cut", juce::StringArray { "Gerade", "80 Hz", "300 Hz", "80+300 Hz" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterBool> ("BYPASS",    "Bypass",    false));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("MIC_MODE",  "Line / Mic", false));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("PAD",       "Pad -20dB",  false));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("PHASE",     "180 Phase",  false));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("AUTO_GAIN", "Auto Gain",  true));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("VU_OUT",    "VU In/Out",  true)); // false = IN, true = OUT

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

    transformerLowShelf.prepare (spec);
    transformerLowShelf.reset();
}

bool SaturadorAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SaturadorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    int numSamples  = buffer.getNumSamples();
    int numChannels = buffer.getNumChannels();

    // Medir nivel RMS de entrada para el medidor VU
    float inRms = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
        inRms = std::max (inRms, buffer.getRMSLevel (ch, 0, numSamples));
    inputLevelDb.store (juce::Decibels::gainToDecibels (inRms, -60.0f));

    bool isBypassed = *apvts.getRawParameterValue ("BYPASS") > 0.5f;
    if (isBypassed)
    {
        outputLevelDb.store (-60.0f);
        return;
    }

    // Tabla de los 12 pasos reales en dB del plano de 1959
    static const float stepDbTable[12] = { 3.0f, 9.0f, 18.0f, 24.0f, 34.0f, 40.0f, 46.0f, 52.0f, 58.0f, 64.0f, 70.0f, 76.0f };
    int stepIdx     = juce::jlimit (0, 11, static_cast<int> (*apvts.getRawParameterValue ("GAIN_STEP")));
    float stepDb    = stepDbTable[stepIdx];

    float level     = *apvts.getRawParameterValue ("LEVEL");
    float mix       = *apvts.getRawParameterValue ("MIX");
    int hiCutIdx    = static_cast<int> (*apvts.getRawParameterValue ("HI_CUT"));
    int loCutIdx    = static_cast<int> (*apvts.getRawParameterValue ("LO_CUT"));
    bool isMic      = *apvts.getRawParameterValue ("MIC_MODE") > 0.5f;
    bool isPad      = *apvts.getRawParameterValue ("PAD") > 0.5f;
    bool isPhase    = *apvts.getRawParameterValue ("PHASE") > 0.5f;
    bool isAutoGain = *apvts.getRawParameterValue ("AUTO_GAIN") > 0.5f;

    // Guardar copia limpia (Dry)
    dryBuffer.setSize (numChannels, numSamples, false, false, true);
    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    // 1. Etapa de entrada del plano: LINE aplica atenuacion de -28 dB antes de la primera EF804S
    float modeDb = isMic ? 0.0f : -28.0f;
    float padDb  = isPad ? -20.0f : 0.0f;
    float effectiveDriveDb = juce::jmax (0.0f, stepDb + modeDb + padDb);
    float driveLinear = juce::Decibels::decibelsToGain (effectiveDriveDb * 0.42f); // Escalado musical para DAW

    // 2. Filtros LC originales del esquemático (80 Hz, 300 Hz, 3 kHz) + Transformador Mumetal BV Nr. 511/512
    double sr = getSampleRate();
    float hpFreq = 20.0f;
    if (loCutIdx == 1) hpFreq = 80.0f;
    else if (loCutIdx == 2) hpFreq = 300.0f;
    else if (loCutIdx == 3) hpFreq = 400.0f;

    *highPassFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, hpFreq, 0.78f);

    float lpFreq = (hiCutIdx == 1) ? 3000.0f : 22000.0f;
    *lowPassFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, lpFreq, 0.75f);

    // Realce armónico sutil de núcleo de hierro en 55 Hz proporcional al empuje
    float ironBoost = 1.0f + std::min (0.28f, (driveLinear - 1.0f) * 0.025f);
    *transformerLowShelf.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (sr, 55.0f, 0.7f, ironBoost);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);

    transformerLowShelf.process (context);
    if (loCutIdx > 0)
        highPassFilter.process (context);

    // 3. Cascada de válvulas Pentodo EF804S (x3) + Etapa de salida E83F con Oversampling 4x
    auto osBlock = oversampling->processSamplesUp (block);
    for (size_t ch = 0; ch < osBlock.getNumChannels(); ++ch)
    {
        auto* data = osBlock.getChannelPointer (ch);
        for (size_t i = 0; i < osBlock.getNumSamples(); ++i)
        {
            float x = data[i] * driveLinear;
            // Etapa 1 y 2: Pentodos EF804S (armónicos pares cálidos)
            float stage1 = std::tanh (x + 0.14f * (x * x));
            // Etapa 3: Pentodo de potencia E83F (compresión suave simétrica/asimétrica)
            float stage2 = std::tanh (stage1 * 1.15f) - 0.08f * std::tanh (stage1 * 0.4f);
            data[i] = stage2;
        }
    }
    oversampling->processSamplesDown (block);

    if (hiCutIdx > 0)
        lowPassFilter.process (context);

    // 4. Auto-Gain calibrado
    if (isAutoGain && driveLinear > 1.0f)
    {
        float comp = 1.0f / std::pow (driveLinear, 0.62f);
        buffer.applyGain (comp);
    }

    // 5. Mezcla Dry / Wet + Nivel de salida + Inversión de fase 180°
    float phaseSign = isPhase ? -1.0f : 1.0f;
    float outRms = 0.0f;

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* wetData = buffer.getWritePointer (ch);
        const auto* dryData = dryBuffer.getReadPointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            float blended = dryData[i] * (1.0f - mix) + wetData[i] * mix;
            wetData[i] = blended * level * phaseSign;
        }
        outRms = std::max (outRms, buffer.getRMSLevel (ch, 0, numSamples));
    }

    outputLevelDb.store (juce::Decibels::gainToDecibels (outRms, -60.0f));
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
