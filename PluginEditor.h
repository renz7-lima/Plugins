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

class SaturadorAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    SaturadorAudioProcessorEditor (SaturadorAudioProcessor&);
    ~SaturadorAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    void timerCallback() override;
    void showPresetMenu();

    SaturadorAudioProcessor& audioProcessor;
    V76LookAndFeel v76LookAndFeel;

    juce::Image cachedBackground;
    juce::Image logoImage;
    juce::Image vuMeterImage;

    // Balística de aguja VU (-20 dB a +3 dB)
    float smoothedVuDb = -20.0f;
    bool isEnglishMode = false; // Clic en el pestillo alterna Alemán / Inglés

    // Navegador de presets estilo UAD
    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton presetMenuBtn { "01. Default Clean Preamp" };

    // Botón Bypass minimalista
    juce::ToggleButton bypassToggle { "" };

    // Perillas principales
    juce::Slider gainSlider;   // 12 pasos (+3 a +76 dB)
    juce::Slider levelSlider;  // LEVEL
    juce::Slider mixSlider;    // MIX (Dry/Wet)
    juce::Slider hiCutSlider;  // Flat / 3 kHz
    juce::Slider loCutSlider;  // Flat / 80 Hz / 300 Hz / 80+300 Hz

    // Interruptores de palanca
    juce::ToggleButton micToggle      { "LINE | MIC" };
    juce::ToggleButton padToggle      { "PAD -20dB" };
    juce::ToggleButton phaseToggle    { "180" };
    juce::ToggleButton autoGainToggle { "AUTO-GAIN" };
    juce::ToggleButton vuSourceToggle { "IN | OUT" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> gainAtt, levelAtt, mixAtt, hiCutAtt, loCutAtt;
    std::unique_ptr<ButtonAttachment> bypassAtt, micAtt, padAtt, phaseAtt, autoGainAtt, vuSourceAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SaturadorAudioProcessorEditor)
};
