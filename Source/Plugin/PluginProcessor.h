#pragma once

#include "DSP/Engine/SolisDSPChain.h"
#include "Presets/PresetManager.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

class SolisAudioProcessor final : public juce::AudioProcessor,
                                  private juce::AsyncUpdater
{
public:
    SolisAudioProcessor();
    ~SolisAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    bool supportsDoublePrecisionProcessing() const override { return true; }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    void processBlock (juce::AudioBuffer<double>& buffer, juce::MidiBuffer& midiMessages) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const juce::AudioProcessorValueTreeState& getAPVTS() const noexcept { return apvts; }

    Solis::Presets::PresetManager& getPresetManager() noexcept { return presetManager; }
    const Solis::Presets::PresetManager& getPresetManager() const noexcept { return presetManager; }

    const Solis::DSP::MeterBridge& getMeterBridge() const noexcept { return dspChain.getMeterBridge(); }

    void setOversamplingSettings (int rtFactorIdx, int offlineFactorIdx, int filterTypeIdx) noexcept;
    int getOsFactorRtIdx() const noexcept      { return osFactorRtIdx.load (std::memory_order_relaxed); }
    int getOsFactorOfflineIdx() const noexcept { return osFactorOfflineIdx.load (std::memory_order_relaxed); }
    int getOsFilterTypeIdx() const noexcept    { return osFilterTypeIdx.load (std::memory_order_relaxed); }

    bool saveUserPreset (const juce::File& file) const;
    bool loadUserPreset (const juce::File& file);

private:
    void handleAsyncUpdate() override;
    Solis::DSP::ProcessParams gatherParams() const noexcept;

    template <typename SampleType>
    void processAudio (juce::AudioBuffer<SampleType>& buffer) noexcept;

    juce::AudioProcessorValueTreeState apvts;
    Solis::Presets::PresetManager      presetManager;
    Solis::DSP::SolisDSPChain          dspChain;

    std::atomic<float>* pBypass            = nullptr;
    std::atomic<float>* pDeltaListen       = nullptr;
    std::atomic<float>* pV76Model          = nullptr;
    std::atomic<float>* pInputMode         = nullptr;
    std::atomic<float>* pInputPad          = nullptr;
    std::atomic<float>* pInputTrimDb       = nullptr;
    std::atomic<float>* pPolarity          = nullptr;
    std::atomic<float>* pVuRefDbfs         = nullptr;
    std::atomic<float>* pInputFixedFilters = nullptr;
    std::atomic<float>* pHighCut           = nullptr;
    std::atomic<float>* pLowCut            = nullptr;
    std::atomic<float>* pInductorCore      = nullptr;
    std::atomic<float>* pFilterLocation    = nullptr;
    std::atomic<float>* pChannelMode       = nullptr;
    std::atomic<float>* pMixPercent        = nullptr;
    std::atomic<float>* pDcBlockerHz       = nullptr;
    std::atomic<float>* pOutputLevelDb     = nullptr;
    std::atomic<float>* pAutoGainMode      = nullptr;
    std::atomic<float>* pSafetyLimiter     = nullptr;

    std::atomic<int> osFactorRtIdx       { 2 };
    std::atomic<int> osFactorOfflineIdx  { 3 };
    std::atomic<int> osFilterTypeIdx     { 0 };
    std::atomic<int> lastReportedLatency { -1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SolisAudioProcessor)
};
