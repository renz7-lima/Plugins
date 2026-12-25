#include "Plugin/PluginProcessor.h"

#include "Parameters/ModelSpecs.h"
#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"
#include "Plugin/PluginEditor.h"

#include <algorithm>
#include <memory>

SolisAudioProcessor::SolisAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", Solis::createParameterLayout()),
      presetManager (apvts)
{
    pBypass            = apvts.getRawParameterValue (Solis::ParamIDs::bypass);
    pDeltaListen       = apvts.getRawParameterValue (Solis::ParamIDs::deltaListen);
    pV76Model          = apvts.getRawParameterValue (Solis::ParamIDs::v76Model);
    pInputMode         = apvts.getRawParameterValue (Solis::ParamIDs::inputMode);
    pInputPad          = apvts.getRawParameterValue (Solis::ParamIDs::inputPad);
    pInputTrimDb       = apvts.getRawParameterValue (Solis::ParamIDs::inputTrimDb);
    pPolarity          = apvts.getRawParameterValue (Solis::ParamIDs::polarityInvert);
    pVuRefDbfs         = apvts.getRawParameterValue (Solis::ParamIDs::vuRefDbfs);
    pInputFixedFilters = apvts.getRawParameterValue (Solis::ParamIDs::inputFixedFilters);
    pHighCut           = apvts.getRawParameterValue (Solis::ParamIDs::highCut);
    pLowCut            = apvts.getRawParameterValue (Solis::ParamIDs::lowCut);
    pInductorCore      = apvts.getRawParameterValue (Solis::ParamIDs::inductorCore);
    pFilterLocation    = apvts.getRawParameterValue (Solis::ParamIDs::filterLocation);
    pChannelMode       = apvts.getRawParameterValue (Solis::ParamIDs::channelMode);
    pMixPercent        = apvts.getRawParameterValue (Solis::ParamIDs::mixPercent);
    pDcBlockerHz       = apvts.getRawParameterValue (Solis::ParamIDs::dcBlockerHz);
    pOutputLevelDb     = apvts.getRawParameterValue (Solis::ParamIDs::outputLevelDb);
    pAutoGainMode      = apvts.getRawParameterValue (Solis::ParamIDs::autoGainMode);
    pSafetyLimiter     = apvts.getRawParameterValue (Solis::ParamIDs::safetyLimiter);
}

SolisAudioProcessor::~SolisAudioProcessor()
{
    cancelPendingUpdate();
}

void SolisAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int numChannels = std::max (1, getTotalNumOutputChannels());
    dspChain.prepare (sampleRate, samplesPerBlock, numChannels, true);

    const int latency = dspChain.getLatencyInSamples();
    lastReportedLatency.store (latency, std::memory_order_relaxed);
    setLatencySamples (latency);
}

void SolisAudioProcessor::releaseResources()
{
    dspChain.reset();
}

bool SolisAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainIn  = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainIn != mainOut)
        return false;

    return mainOut == juce::AudioChannelSet::mono()
        || mainOut == juce::AudioChannelSet::stereo();
}

void SolisAudioProcessor::setOversamplingSettings (int rtFactorIdx,
                                                   int offlineFactorIdx,
                                                   int filterTypeIdx) noexcept
{
    osFactorRtIdx.store      (std::clamp (rtFactorIdx,      0, 4), std::memory_order_relaxed);
    osFactorOfflineIdx.store (std::clamp (offlineFactorIdx, 0, 4), std::memory_order_relaxed);
    osFilterTypeIdx.store    (std::clamp (filterTypeIdx,    0, 1), std::memory_order_relaxed);
}

bool SolisAudioProcessor::saveUserPreset (const juce::File& file) const
{
    return presetManager.savePresetToFile (file,
                                           osFactorRtIdx.load (std::memory_order_relaxed),
                                           osFactorOfflineIdx.load (std::memory_order_relaxed),
                                           osFilterTypeIdx.load (std::memory_order_relaxed));
}

bool SolisAudioProcessor::loadUserPreset (const juce::File& file)
{
    int rt  = osFactorRtIdx.load (std::memory_order_relaxed);
    int off = osFactorOfflineIdx.load (std::memory_order_relaxed);
    int flt = osFilterTypeIdx.load (std::memory_order_relaxed);

    if (!presetManager.loadPresetFromFile (file, rt, off, flt))
        return false;

    setOversamplingSettings (rt, off, flt);
    return true;
}

void SolisAudioProcessor::handleAsyncUpdate()
{
    setLatencySamples (lastReportedLatency.load (std::memory_order_relaxed));
}

Solis::DSP::ProcessParams SolisAudioProcessor::gatherParams() const noexcept
{
    Solis::DSP::ProcessParams p;
    p.bypass            = (pBypass->load (std::memory_order_relaxed) > 0.5f);
    p.deltaListen       = (pDeltaListen->load (std::memory_order_relaxed) > 0.5f);
    p.v76Model          = static_cast<Solis::V76Model> (static_cast<int> (pV76Model->load (std::memory_order_relaxed)));
    p.inputMode         = static_cast<Solis::InputMode> (static_cast<int> (pInputMode->load (std::memory_order_relaxed)));
    p.inputPad          = static_cast<Solis::InputPad> (static_cast<int> (pInputPad->load (std::memory_order_relaxed)));
    p.inputTrimDb       = static_cast<double> (pInputTrimDb->load (std::memory_order_relaxed));
    p.polarityInv       = (pPolarity->load (std::memory_order_relaxed) > 0.5f);
    p.vuRefDbfs         = static_cast<double> (pVuRefDbfs->load (std::memory_order_relaxed));
    p.inputFixedFilters = (pInputFixedFilters->load (std::memory_order_relaxed) > 0.5f);
    p.highCut           = static_cast<Solis::HighCutOption> (static_cast<int> (pHighCut->load (std::memory_order_relaxed)));
    p.lowCut            = static_cast<Solis::LowCutOption> (static_cast<int> (pLowCut->load (std::memory_order_relaxed)));
    p.inductorCore      = static_cast<Solis::InductorCore> (static_cast<int> (pInductorCore->load (std::memory_order_relaxed)));
    p.filterLocation    = static_cast<Solis::FilterLocation> (static_cast<int> (pFilterLocation->load (std::memory_order_relaxed)));
    p.channelMode       = static_cast<Solis::ChannelMode> (static_cast<int> (pChannelMode->load (std::memory_order_relaxed)));
    p.mixPercent        = static_cast<double> (pMixPercent->load (std::memory_order_relaxed));
    p.dcBlockerMode     = static_cast<Solis::DCBlockerMode> (static_cast<int> (pDcBlockerHz->load (std::memory_order_relaxed)));
    p.outputLevelDb     = static_cast<double> (pOutputLevelDb->load (std::memory_order_relaxed));
    p.autoGainMode      = static_cast<Solis::AutoGainMode> (static_cast<int> (pAutoGainMode->load (std::memory_order_relaxed)));
    p.safetyLimiter     = (pSafetyLimiter->load (std::memory_order_relaxed) > 0.5f);

    p.osFactorRtIdx      = osFactorRtIdx.load (std::memory_order_relaxed);
    p.osFactorOfflineIdx = osFactorOfflineIdx.load (std::memory_order_relaxed);
    p.osFilterTypeIdx    = osFilterTypeIdx.load (std::memory_order_relaxed);
    p.osMaxQuality       = dspChain.getPreparedMaxQuality();
    return p;
}

template <typename SampleType>
void SolisAudioProcessor::processAudio (juce::AudioBuffer<SampleType>& buffer) noexcept
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto ch = totalNumInputChannels; ch < totalNumOutputChannels; ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    const auto params = gatherParams();
    dspChain.process (buffer, params, isNonRealtime());

    const int newLatency = dspChain.getLatencyInSamples();
    if (newLatency != lastReportedLatency.load (std::memory_order_relaxed))
    {
        lastReportedLatency.store (newLatency, std::memory_order_relaxed);
        triggerAsyncUpdate();
    }
}

void SolisAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                        juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    processAudio (buffer);
}

void SolisAudioProcessor::processBlock (juce::AudioBuffer<double>& buffer,
                                        juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    processAudio (buffer);
}

juce::AudioProcessorEditor* SolisAudioProcessor::createEditor()
{
    return new SolisAudioProcessorEditor (*this);
}

int SolisAudioProcessor::getNumPrograms()
{
    return presetManager.getNumFactoryPresets();
}

int SolisAudioProcessor::getCurrentProgram()
{
    return std::max (0, presetManager.getCurrentPresetIndex());
}

void SolisAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= presetManager.getNumFactoryPresets())
        return;

    presetManager.applyFactoryPreset (index);
}

const juce::String SolisAudioProcessor::getProgramName (int index)
{
    return presetManager.getFactoryPresetName (index);
}

void SolisAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

void SolisAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    auto existingSettings = state.getChildWithName ("SETTINGS");
    if (existingSettings.isValid())
        state.removeChild (existingSettings, nullptr);

    juce::ValueTree settings ("SETTINGS");
    settings.setProperty (Solis::SettingIDs::osFactorRt,      osFactorRtIdx.load (std::memory_order_relaxed),      nullptr);
    settings.setProperty (Solis::SettingIDs::osFactorOffline, osFactorOfflineIdx.load (std::memory_order_relaxed), nullptr);
    settings.setProperty (Solis::SettingIDs::osFilterType,    osFilterTypeIdx.load (std::memory_order_relaxed),    nullptr);
    settings.setProperty ("currentPreset",                    presetManager.getCurrentPresetIndex(),                nullptr);
    state.addChild (settings, -1, nullptr);

    if (std::unique_ptr<juce::XmlElement> xml { state.createXml() })
        copyXmlToBinary (*xml, destData);
}

void SolisAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState == nullptr || !xmlState->hasTagName (apvts.state.getType()))
        return;

    auto tree = juce::ValueTree::fromXml (*xmlState);
    if (!tree.isValid())
        return;

    if (auto settings = tree.getChildWithName ("SETTINGS"); settings.isValid())
    {
        setOversamplingSettings (
            static_cast<int> (settings.getProperty (Solis::SettingIDs::osFactorRt,      2)),
            static_cast<int> (settings.getProperty (Solis::SettingIDs::osFactorOffline, 3)),
            static_cast<int> (settings.getProperty (Solis::SettingIDs::osFilterType,    0)));

        const int savedPreset = static_cast<int> (settings.getProperty ("currentPreset", 0));
        presetManager.setCurrentPresetIndex (std::clamp (savedPreset, -1, presetManager.getNumFactoryPresets() - 1));
        tree.removeChild (settings, nullptr);
    }

    apvts.replaceState (tree);
}

juce::AudioProcessorParameter* SolisAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (Solis::ParamIDs::bypass);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SolisAudioProcessor();
}
