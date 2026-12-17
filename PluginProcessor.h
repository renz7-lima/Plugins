#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

struct V76Preset
{
    juce::String category;
    juce::String name;
    int gainStep;     // 0..11 (+3 a +76 dB)
    float level;      // 0.0..1.5
    float mix;        // 0.0..1.0
    int hiCut;        // 0 = Flat, 1 = 3kHz
    int loCut;        // 0 = Flat, 1 = 80Hz, 2 = 300Hz, 3 = 80+300Hz
    bool micMode;     // false = Line (-28dB pad), true = Mic
    bool pad;         // -20dB
    bool phase;       // 180 deg
    bool autoGain;    // Compensacion automatica
};

class SaturadorAudioProcessor : public juce::AudioProcessor
{
public:
    SaturadorAudioProcessor();
    ~SaturadorAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Kronoson V76"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return (int) presets.size(); }
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    const std::vector<V76Preset>& getPresets() const { return presets; }
    void loadPreset (int index);

    // Niveles RMS atomicos para mover la aguja del medidor VU a 60 FPS sin bloqueos
    std::atomic<float> inputLevelDb  { -60.0f };
    std::atomic<float> outputLevelDb { -60.0f };

    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void initPresets();

    std::vector<V76Preset> presets;
    int currentPresetIndex = 0;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> highPassFilter;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> lowPassFilter;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> transformerLowShelf;

    juce::AudioBuffer<float> dryBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SaturadorAudioProcessor)
};
