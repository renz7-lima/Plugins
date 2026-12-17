#pragma once
#include "PluginProcessor.h"

class V76LookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float rotaryStartAngle,
                           const float rotaryEndAngle, juce::Slider& slider) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class SaturadorAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    SaturadorAudioProcessorEditor (SaturadorAudioProcessor&);
    ~SaturadorAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void generateHardwareTexture (int width, int height);

    SaturadorAudioProcessor& audioProcessor;
    V76LookAndFeel v76LookAndFeel;
    juce::Image cachedBackground;

    // Perillas principales
    juce::Slider gainSlider;   // Verstärkung (ranurada metálica)
    juce::Slider levelSlider;  // LEVEL (blanca clásica)
    juce::Slider mixSlider;    // MIX (Dry/Wet)
    juce::Slider hiCutSlider;  // Selector: Gerade / 3 kHz
    juce::Slider loCutSlider;  // Selector: Gerade / 80 Hz / 300 Hz / 80+300 Hz

    // 5 Interruptores de palanca izquierdos
    juce::ToggleButton bypassToggle   { "BYPASS" };
    juce::ToggleButton micToggle      { "LINE | MIC" };
    juce::ToggleButton padToggle      { "PAD -20dB" };
    juce::ToggleButton phaseToggle    { "180 PHASE" };
    juce::ToggleButton autoGainToggle { "AUTO-GAIN" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> gainAtt, levelAtt, mixAtt, hiCutAtt, loCutAtt;
    std::unique_ptr<ButtonAttachment> bypassAtt, micAtt, padAtt, phaseAtt, autoGainAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SaturadorAudioProcessorEditor)
};
