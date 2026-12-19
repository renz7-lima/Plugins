#pragma once

#include "Plugin/PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

class SolisAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit SolisAudioProcessorEditor (SolisAudioProcessor& processor);
    ~SolisAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;

    SolisAudioProcessor& audioProcessor;

    float vuInDb      = -60.0f;
    float vuOutDb     = -60.0f;
    float peakOutDb   = -120.0f;
    int   osFactor    = 4;
    int   latencySamp = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SolisAudioProcessorEditor)
};
