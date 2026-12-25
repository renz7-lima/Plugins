#pragma once

#include "Plugin/PluginProcessor.h"
#include "UI/SettingsOverlay.h"
#include "UI/SolisLookAndFeel.h"
#include "UI/VUMeterComponent.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

class SolisAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit SolisAudioProcessorEditor (SolisAudioProcessor& processorRef);
    ~SolisAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void updateModelDependentUI();
    void updatePresetUI();
    void updateOsSummary();
    void stepPreset (int delta);
    void showPresetMenu();
    void populateChoiceBox (juce::ComboBox& box, const juce::String& paramID) const;
    void setupCaption (juce::Label& label, const juce::String& text, juce::Justification just);

    juce::Rectangle<int> scaledRect (int x, int y, int w, int h) const noexcept;

    SolisAudioProcessor& processor;
    Solis::UI::SolisLookAndFeel lookAndFeel;

    // Header
    juce::ComboBox   modelBox;
    juce::TextButton presetPrevBtn { "<" };
    juce::ComboBox   presetBox;
    juce::TextButton presetNextBtn { ">" };
    juce::TextButton presetSaveBtn { "FILE" };
    juce::TextButton bypassBtn     { "BYPASS" };
    juce::TextButton deltaBtn      { "DELTA" };
    juce::Label      osBadgeLabel;
    juce::TextButton settingsBtn   { "OS" };

    // Meters
    Solis::UI::VUMeterComponent vuInMeter  { "INPUT" };
    Solis::UI::VUMeterComponent vuOutMeter { "OUTPUT" };

    // Bay 1: Input
    juce::Label        inTrimLabel;
    juce::Slider       inTrimSlider;
    juce::Label        inModeLabel;
    juce::ComboBox     inModeBox;
    juce::Label        inPadLabel;
    juce::ComboBox     inPadBox;
    juce::ToggleButton polarityBtn          { "PHASE 180" };
    juce::ToggleButton inputFixedFiltersBtn { "40/15K" };

    // Bay 2: Passive EQ & Core
    juce::Label    lowCutLabel;
    juce::ComboBox lowCutBox;
    juce::Label    lowCutInfoLabel;
    juce::Label    highCutLabel;
    juce::ComboBox highCutBox;
    juce::Label    inductorCoreLabel;
    juce::ComboBox inductorCoreBox;
    juce::Label    filterLocLabel;
    juce::ComboBox filterLocBox;
    juce::Label    dcBlockerLabel;
    juce::ComboBox dcBlockerBox;
    juce::Label    vuRefLabel;
    juce::Slider   vuRefSlider;

    // Bay 3: Output & Parallel
    juce::Label        outLevelLabel;
    juce::Slider       outLevelSlider;
    juce::Label        mixLabel;
    juce::Slider       mixSlider;
    juce::ToggleButton safetyLimiterBtn { "SAFETY SOFT LIMIT" };

    // Bay 4: Stereo / AutoGain / Engine status
    juce::Label    channelModeLabel;
    juce::ComboBox channelModeBox;
    juce::Label    autoGainLabel;
    juce::ComboBox autoGainBox;
    juce::Label    osSummaryLabel;

    // Overlay & async chooser
    Solis::UI::SettingsOverlay        settingsOverlay;
    std::unique_ptr<juce::FileChooser> presetChooser;

    // APVTS attachments (declared after controls for safe reverse destruction)
    std::unique_ptr<ButtonAttachment>   bypassAtt;
    std::unique_ptr<ButtonAttachment>   deltaAtt;
    std::unique_ptr<ComboBoxAttachment> modelAtt;

    std::unique_ptr<SliderAttachment>   inTrimAtt;
    std::unique_ptr<ComboBoxAttachment> inModeAtt;
    std::unique_ptr<ComboBoxAttachment> inPadAtt;
    std::unique_ptr<ButtonAttachment>   polarityAtt;
    std::unique_ptr<ButtonAttachment>   inputFixedFiltersAtt;

    std::unique_ptr<ComboBoxAttachment> lowCutAtt;
    std::unique_ptr<ComboBoxAttachment> highCutAtt;
    std::unique_ptr<ComboBoxAttachment> inductorCoreAtt;
    std::unique_ptr<ComboBoxAttachment> filterLocAtt;
    std::unique_ptr<ComboBoxAttachment> dcBlockerAtt;
    std::unique_ptr<SliderAttachment>   vuRefAtt;

    std::unique_ptr<SliderAttachment>   outLevelAtt;
    std::unique_ptr<SliderAttachment>   mixAtt;
    std::unique_ptr<ButtonAttachment>   safetyLimiterAtt;

    std::unique_ptr<ComboBoxAttachment> channelModeAtt;
    std::unique_ptr<ComboBoxAttachment> autoGainAtt;

    int lastModelIdx  = -1;
    int lastPresetIdx = -2;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SolisAudioProcessorEditor)
};
