#pragma once
#include "PluginProcessor.h"

class SaturadorAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    SaturadorAudioProcessorEditor (SaturadorAudioProcessor&);
    ~SaturadorAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    SaturadorAudioProcessor& audioProcessor;

    juce::Slider driveSlider, toneSlider, outputSlider;
    juce::Label driveLabel, toneLabel, outputLabel;

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> driveAttachment, toneAttachment, outputAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SaturadorAudioProcessorEditor)
};
