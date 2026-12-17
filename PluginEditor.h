#pragma once
#include "PluginProcessor.h"

// Estilo visual analógico personalizado para perillas y palancas del Kronoson V76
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
    SaturadorAudioProcessor& audioProcessor;
    V76LookAndFeel v76LookAndFeel;

    // Perillas principales
    juce::Slider gainSlider;   // Verstärkung (perilla metálica ranurada)
    juce::Slider levelSlider;  // LEVEL (perilla blanca clásica)
    juce::Slider hiCutSlider;  // Selector discreto: Gerade / 3 kHz
    juce::Slider loCutSlider;  // Selector discreto: Gerade / 80 Hz / 300 Hz / 80+300 Hz

    // 4 Interruptores de palanca izquierdos
    juce::ToggleButton bypassToggle { "BYPASS" };
    juce::ToggleButton micToggle    { "LINE | MIC" };
    juce::ToggleButton padToggle    { "PAD" };
    juce::ToggleButton phaseToggle  { "180" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> gainAtt, levelAtt, hiCutAtt, loCutAtt;
    std::unique_ptr<ButtonAttachment> bypassAtt, micAtt, padAtt, phaseAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SaturadorAudioProcessorEditor)
};
