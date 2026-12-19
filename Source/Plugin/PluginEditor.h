#pragma once

#include "Plugin/PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

class SolisAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit SolisAudioProcessorEditor (SolisAudioProcessor& processor);
    ~SolisAudioProcessorEditor() override = default;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    SolisAudioProcessor& audioProcessor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SolisAudioProcessorEditor)
};
