#include "Plugin/PluginEditor.h"

#include "Parameters/ModelSpecs.h"
#include "Parameters/ParameterIDs.h"

#include <cmath>

namespace
{
    constexpr float kBaseWidth  = 960.0f;
    constexpr float kBaseHeight = 540.0f;
}

SolisAudioProcessorEditor::SolisAudioProcessorEditor (SolisAudioProcessor& processorRef)
    : AudioProcessorEditor (&processorRef),
      processor (processorRef),
      settingsOverlay (processorRef)
{
    setLookAndFeel (&lookAndFeel);

    auto& apvts = processor.getAPVTS();

    // Header controls
    populateChoiceBox (modelBox, Solis::ParamIDs::v76Model);
    addAndMakeVisible (modelBox);

    auto& pm = processor.getPresetManager();
    for (int i = 0; i < pm.getNumFactoryPresets(); ++i)
        presetBox.addItem (pm.getFactoryPresetName (i), i + 1);
    presetBox.setTextWhenNothingSelected (pm.getActivePresetName());
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0 && idx < processor.getNumPrograms())
        {
            processor.setCurrentProgram (idx);
            lastPresetIdx = idx;
            updateModelDependentUI();
        }
    };
    addAndMakeVisible (presetBox);

    presetPrevBtn.onClick = [this] { stepPreset (-1); };
    presetNextBtn.onClick = [this] { stepPreset (1); };
    presetSaveBtn.onClick = [this] { showPresetMenu(); };
    addAndMakeVisible (presetPrevBtn);
    addAndMakeVisible (presetNextBtn);
    addAndMakeVisible (presetSaveBtn);

    bypassBtn.setClickingTogglesState (true);
    bypassBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (Solis::UI::Palette::bypassRed));
    addAndMakeVisible (bypassBtn);

    deltaBtn.setClickingTogglesState (true);
    deltaBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (Solis::UI::Palette::brassAccent));
    addAndMakeVisible (deltaBtn);

    osBadgeLabel.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    osBadgeLabel.setColour (juce::Label::backgroundColourId, juce::Colour (Solis::UI::Palette::bezelDark));
    osBadgeLabel.setColour (juce::Label::outlineColourId,    juce::Colour (Solis::UI::Palette::bayBorder));
    osBadgeLabel.setColour (juce::Label::textColourId,       juce::Colour (Solis::UI::Palette::amberGlow));
    osBadgeLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (osBadgeLabel);

    settingsBtn.setClickingTogglesState (true);
    settingsBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (Solis::UI::Palette::brassAccent));
    settingsBtn.onClick = [this]
    {
        const bool show = settingsBtn.getToggleState();
        if (show)
            settingsOverlay.syncFromProcessor();
        settingsOverlay.setVisible (show);
        if (show)
            settingsOverlay.toFront (true);
    };
    addAndMakeVisible (settingsBtn);

    // VU meters
    addAndMakeVisible (vuInMeter);
    addAndMakeVisible (vuOutMeter);

    // Bay 1: Input
    setupCaption (inTrimLabel, "INPUT TRIM", juce::Justification::centred);
    inTrimSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    inTrimSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    inTrimSlider.setTextValueSuffix (" dB");
    addAndMakeVisible (inTrimSlider);

    setupCaption (inModeLabel, "INPUT MODE", juce::Justification::centredLeft);
    populateChoiceBox (inModeBox, Solis::ParamIDs::inputMode);
    addAndMakeVisible (inModeBox);

    setupCaption (inPadLabel, "INPUT PAD", juce::Justification::centredLeft);
    populateChoiceBox (inPadBox, Solis::ParamIDs::inputPad);
    addAndMakeVisible (inPadBox);

    addAndMakeVisible (polarityBtn);
    addAndMakeVisible (inputFixedFiltersBtn);

    // Bay 2: Passive EQ & Core
    setupCaption (lowCutLabel, "LOW CUT", juce::Justification::centredLeft);
    populateChoiceBox (lowCutBox, Solis::ParamIDs::lowCut);
    addAndMakeVisible (lowCutBox);

    lowCutInfoLabel.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::plain)));
    lowCutInfoLabel.setColour (juce::Label::textColourId, juce::Colour (Solis::UI::Palette::amberGlow));
    lowCutInfoLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (lowCutInfoLabel);

    setupCaption (highCutLabel, "HIGH CUT", juce::Justification::centredLeft);
    populateChoiceBox (highCutBox, Solis::ParamIDs::highCut);
    addAndMakeVisible (highCutBox);

    setupCaption (inductorCoreLabel, "INDUCTOR CORE", juce::Justification::centredLeft);
    populateChoiceBox (inductorCoreBox, Solis::ParamIDs::inductorCore);
    addAndMakeVisible (inductorCoreBox);

    setupCaption (filterLocLabel, "FILTER LOCATION", juce::Justification::centredLeft);
    populateChoiceBox (filterLocBox, Solis::ParamIDs::filterLocation);
    addAndMakeVisible (filterLocBox);

    setupCaption (dcBlockerLabel, "DC BLOCKER", juce::Justification::centredLeft);
    populateChoiceBox (dcBlockerBox, Solis::ParamIDs::dcBlockerHz);
    addAndMakeVisible (dcBlockerBox);

    setupCaption (vuRefLabel, "VU REF (dBFS)", juce::Justification::centredLeft);
    vuRefSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    vuRefSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 18);
    addAndMakeVisible (vuRefSlider);

    // Bay 3: Output & Mix
    setupCaption (outLevelLabel, "OUTPUT LEVEL", juce::Justification::centred);
    outLevelSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    outLevelSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    outLevelSlider.setTextValueSuffix (" dB");
    addAndMakeVisible (outLevelSlider);

    setupCaption (mixLabel, "DRY / WET MIX", juce::Justification::centred);
    mixSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    mixSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 58, 16);
    mixSlider.setTextValueSuffix (" %");
    addAndMakeVisible (mixSlider);

    addAndMakeVisible (safetyLimiterBtn);

    // Bay 4: Stereo / AutoGain / Engine Status
    setupCaption (channelModeLabel, "STEREO MODE", juce::Justification::centredLeft);
    populateChoiceBox (channelModeBox, Solis::ParamIDs::channelMode);
    addAndMakeVisible (channelModeBox);

    setupCaption (autoGainLabel, "AUTO GAIN", juce::Justification::centredLeft);
    populateChoiceBox (autoGainBox, Solis::ParamIDs::autoGainMode);
    addAndMakeVisible (autoGainBox);

    osSummaryLabel.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::plain)));
    osSummaryLabel.setColour (juce::Label::backgroundColourId, juce::Colour (Solis::UI::Palette::bezelDark));
    osSummaryLabel.setColour (juce::Label::outlineColourId,    juce::Colour (Solis::UI::Palette::bayBorder));
    osSummaryLabel.setColour (juce::Label::textColourId,       juce::Colour (Solis::UI::Palette::silkCream));
    osSummaryLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (osSummaryLabel);

    // Oversampling settings popover
    settingsOverlay.onCloseRequested = [this]
    {
        settingsBtn.setToggleState (false, juce::dontSendNotification);
        settingsOverlay.setVisible (false);
    };
    addChildComponent (settingsOverlay);

    // Attach parameters
    bypassAtt            = std::make_unique<ButtonAttachment>   (apvts, Solis::ParamIDs::bypass,            bypassBtn);
    deltaAtt             = std::make_unique<ButtonAttachment>   (apvts, Solis::ParamIDs::deltaListen,       deltaBtn);
    modelAtt             = std::make_unique<ComboBoxAttachment> (apvts, Solis::ParamIDs::v76Model,          modelBox);

    inTrimAtt            = std::make_unique<SliderAttachment>   (apvts, Solis::ParamIDs::inputTrimDb,       inTrimSlider);
    inModeAtt            = std::make_unique<ComboBoxAttachment> (apvts, Solis::ParamIDs::inputMode,         inModeBox);
    inPadAtt             = std::make_unique<ComboBoxAttachment> (apvts, Solis::ParamIDs::inputPad,          inPadBox);
    polarityAtt          = std::make_unique<ButtonAttachment>   (apvts, Solis::ParamIDs::polarityInvert,    polarityBtn);
    inputFixedFiltersAtt = std::make_unique<ButtonAttachment>   (apvts, Solis::ParamIDs::inputFixedFilters, inputFixedFiltersBtn);

    lowCutAtt            = std::make_unique<ComboBoxAttachment> (apvts, Solis::ParamIDs::lowCut,            lowCutBox);
    highCutAtt           = std::make_unique<ComboBoxAttachment> (apvts, Solis::ParamIDs::highCut,           highCutBox);
    inductorCoreAtt      = std::make_unique<ComboBoxAttachment> (apvts, Solis::ParamIDs::inductorCore,      inductorCoreBox);
    filterLocAtt         = std::make_unique<ComboBoxAttachment> (apvts, Solis::ParamIDs::filterLocation,    filterLocBox);
    dcBlockerAtt         = std::make_unique<ComboBoxAttachment> (apvts, Solis::ParamIDs::dcBlockerHz,       dcBlockerBox);
    vuRefAtt             = std::make_unique<SliderAttachment>   (apvts, Solis::ParamIDs::vuRefDbfs,         vuRefSlider);

    outLevelAtt          = std::make_unique<SliderAttachment>   (apvts, Solis::ParamIDs::outputLevelDb,     outLevelSlider);
    mixAtt               = std::make_unique<SliderAttachment>   (apvts, Solis::ParamIDs::mixPercent,        mixSlider);
    safetyLimiterAtt     = std::make_unique<ButtonAttachment>   (apvts, Solis::ParamIDs::safetyLimiter,     safetyLimiterBtn);

    channelModeAtt       = std::make_unique<ComboBoxAttachment> (apvts, Solis::ParamIDs::channelMode,       channelModeBox);
    autoGainAtt          = std::make_unique<ComboBoxAttachment> (apvts, Solis::ParamIDs::autoGainMode,      autoGainBox);

    setResizable (true, true);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio (static_cast<double> (kBaseWidth) / static_cast<double> (kBaseHeight));
    setResizeLimits (768, 432, 1440, 810);
    setSize (static_cast<int> (kBaseWidth), static_cast<int> (kBaseHeight));

    updateModelDependentUI();
    updatePresetUI();
    updateOsSummary();
    startTimerHz (30);
}

SolisAudioProcessorEditor::~SolisAudioProcessorEditor()
{
    stopTimer();
    presetChooser.reset();
    setLookAndFeel (nullptr);
}

void SolisAudioProcessorEditor::stepPreset (int delta)
{
    const int count = processor.getNumPrograms();
    if (count <= 0)
        return;

    const int current = processor.getPresetManager().getCurrentPresetIndex();
    const int next = (current < 0)
        ? ((delta >= 0) ? 0 : (count - 1))
        : (current + delta + count) % count;

    processor.setCurrentProgram (next);
    updatePresetUI();
    updateModelDependentUI();
}

void SolisAudioProcessorEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, "Save Preset...");
    menu.addItem (2, "Load Preset...");
    menu.addSeparator();
    menu.addItem (3, "Open Presets Folder");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetSaveBtn),
        [safeThis = juce::Component::SafePointer<SolisAudioProcessorEditor> (this)] (int result)
        {
            if (safeThis == nullptr || result == 0)
                return;

            const auto dir = safeThis->processor.getPresetManager().getUserPresetsDirectory();

            if (result == 3)
            {
                dir.revealToUser();
                return;
            }

            const bool isSave = (result == 1);
            const auto flags = isSave
                ? (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting)
                : (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles);

            safeThis->presetChooser = std::make_unique<juce::FileChooser> (
                isSave ? "Save Solis Preset" : "Load Solis Preset",
                dir,
                "*.solispreset");

            safeThis->presetChooser->launchAsync (flags,
                [safeThis, isSave] (const juce::FileChooser& chooser)
                {
                    if (safeThis == nullptr)
                        return;

                    const auto file = chooser.getResult();
                    if (file == juce::File())
                        return;

                    if (isSave)
                        (void) safeThis->processor.saveUserPreset (file);
                    else if (safeThis->processor.loadUserPreset (file))
                    {
                        safeThis->lastPresetIdx = -2;
                        safeThis->updatePresetUI();
                        safeThis->updateModelDependentUI();
                        if (safeThis->settingsOverlay.isVisible())
                            safeThis->settingsOverlay.syncFromProcessor();
                    }
                });
        });
}

void SolisAudioProcessorEditor::populateChoiceBox (juce::ComboBox& box, const juce::String& paramID) const
{
    box.clear (juce::dontSendNotification);
    if (const auto* param = processor.getAPVTS().getParameter (paramID))
    {
        const auto choices = param->getAllValueStrings();
        for (int i = 0; i < choices.size(); ++i)
            box.addItem (choices[i], i + 1);
    }
}

void SolisAudioProcessorEditor::setupCaption (juce::Label& label,
                                              const juce::String& text,
                                              juce::Justification just)
{
    label.setText (text, juce::dontSendNotification);
    label.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    label.setColour (juce::Label::textColourId, juce::Colour (Solis::UI::Palette::silkMuted));
    label.setJustificationType (just);
    addAndMakeVisible (label);
}

juce::Rectangle<int> SolisAudioProcessorEditor::scaledRect (int x, int y, int w, int h) const noexcept
{
    const float sx = static_cast<float> (getWidth())  / kBaseWidth;
    const float sy = static_cast<float> (getHeight()) / kBaseHeight;
    return {
        static_cast<int> (std::lround (static_cast<float> (x) * sx)),
        static_cast<int> (std::lround (static_cast<float> (y) * sy)),
        static_cast<int> (std::lround (static_cast<float> (w) * sx)),
        static_cast<int> (std::lround (static_cast<float> (h) * sy))
    };
}

void SolisAudioProcessorEditor::timerCallback()
{
    const auto& meters = processor.getMeterBridge();
    vuInMeter.setLevels (meters.vuInLeftDb.load (std::memory_order_relaxed),
                         meters.vuInRightDb.load (std::memory_order_relaxed),
                         meters.peakInDb.load (std::memory_order_relaxed));

    vuOutMeter.setLevels (meters.vuOutLeftDb.load (std::memory_order_relaxed),
                          meters.vuOutRightDb.load (std::memory_order_relaxed),
                          meters.peakOutDb.load (std::memory_order_relaxed));

    updateModelDependentUI();
    updatePresetUI();
    updateOsSummary();

    if (settingsOverlay.isVisible())
        settingsOverlay.refreshStatus();
}

void SolisAudioProcessorEditor::updatePresetUI()
{
    const auto& pm = processor.getPresetManager();
    const int idx = pm.getCurrentPresetIndex();
    if (idx == lastPresetIdx)
        return;

    lastPresetIdx = idx;
    if (idx >= 0 && idx < pm.getNumFactoryPresets())
        presetBox.setSelectedItemIndex (idx, juce::dontSendNotification);
    else
    {
        presetBox.setSelectedItemIndex (-1, juce::dontSendNotification);
        presetBox.setTextWhenNothingSelected (pm.getActivePresetName());
    }
}

void SolisAudioProcessorEditor::updateModelDependentUI()
{
    const auto* rawModel = processor.getAPVTS().getRawParameterValue (Solis::ParamIDs::v76Model);
    if (rawModel == nullptr)
        return;

    const int modelIdx = static_cast<int> (rawModel->load (std::memory_order_relaxed));
    if (modelIdx == lastModelIdx)
        return;

    lastModelIdx = modelIdx;
    const auto model = static_cast<Solis::V76Model> (modelIdx);
    const bool eqAvailable = (model != Solis::V76Model::V76_M);

    lowCutBox.setEnabled (eqAvailable);
    highCutBox.setEnabled (eqAvailable);
    inductorCoreBox.setEnabled (eqAvailable);
    filterLocBox.setEnabled (eqAvailable);
    inputFixedFiltersBtn.setEnabled (eqAvailable);

    switch (model)
    {
        case Solis::V76Model::V76_80:  lowCutInfoLabel.setText ("80 / 300 Hz",        juce::dontSendNotification); break;
        case Solis::V76Model::V76_120: lowCutInfoLabel.setText ("120 / 300 Hz",       juce::dontSendNotification); break;
        case Solis::V76Model::V76_S:   lowCutInfoLabel.setText ("30 / 60 / 120 Hz",   juce::dontSendNotification); break;
        case Solis::V76Model::V76_M:   lowCutInfoLabel.setText ("BYPASSED (V76/M)",   juce::dontSendNotification); break;
    }
}

void SolisAudioProcessorEditor::updateOsSummary()
{
    const auto& meters = processor.getMeterBridge();
    const int factor  = meters.activeOsFactor.load (std::memory_order_relaxed);
    const int latency = meters.latencySamples.load (std::memory_order_relaxed);
    const juce::String filterStr = (processor.getOsFilterTypeIdx() == 0) ? "FIR LINEAR" : "IIR MIN";

    osBadgeLabel.setText ("OS " + juce::String (factor) + "x | " + juce::String (latency) + " smp",
                          juce::dontSendNotification);

    osSummaryLabel.setText ("ENGINE STATUS\n\nOS: " + juce::String (factor) + "x (" + filterStr + ")\nLATENCY: "
                                + juce::String (latency) + " smp\nEF804S x3 + E83F",
                            juce::dontSendNotification);
}

void SolisAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Brushed rack chassis background
    juce::ColourGradient bgGrad (juce::Colour (Solis::UI::Palette::chassisTop),    0.0f, 0.0f,
                                 juce::Colour (Solis::UI::Palette::chassisBottom), 0.0f, bounds.getBottom(), false);
    g.setGradientFill (bgGrad);
    g.fillAll();

    // Header strip
    const auto headerRect = scaledRect (0, 0, 960, 56).toFloat();
    g.setColour (juce::Colour (Solis::UI::Palette::headerBg));
    g.fillRect (headerRect);
    g.setColour (juce::Colour (Solis::UI::Palette::brassAccent).withAlpha (0.65f));
    g.drawHorizontalLine (static_cast<int> (headerRect.getBottom()) - 1, 0.0f, bounds.getRight());

    // Brand silkscreen
    g.setColour (juce::Colour (Solis::UI::Palette::silkCream));
    g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
    g.drawText ("SOLIS", scaledRect (24, 10, 72, 36), juce::Justification::centredLeft, false);

    g.setColour (juce::Colour (Solis::UI::Palette::brassAccent));
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    g.drawText ("KRONOSON V76", scaledRect (96, 10, 110, 36), juce::Justification::centredLeft, false);

    // Rack bay panels
    auto drawBay = [&] (int x, int y, int w, int h, const juce::String& title)
    {
        const auto r = scaledRect (x, y, w, h).toFloat();
        g.setColour (juce::Colour (Solis::UI::Palette::bayBg));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (juce::Colour (Solis::UI::Palette::bayBorder));
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);

        const auto hdr = r.withHeight (22.0f * (static_cast<float> (getHeight()) / kBaseHeight));
        g.setColour (juce::Colour (Solis::UI::Palette::brassAccent));
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText (title, hdr.reduced (12.0f, 0.0f).toNearestInt(), juce::Justification::centredLeft, false);
        g.setColour (juce::Colour (Solis::UI::Palette::bayBorder).withAlpha (0.7f));
        g.drawHorizontalLine (static_cast<int> (hdr.getBottom()), r.getX() + 10.0f, r.getRight() - 10.0f);
    };

    drawBay (24,  236, 218, 284, "INPUT STAGE  |  BV 511");
    drawBay (254, 236, 254, 284, "PASSIVE EQ  |  BV 516 / 517a");
    drawBay (520, 236, 218, 284, "OUTPUT STAGE  |  BV 512");
    drawBay (750, 236, 186, 284, "MASTER  |  STEREO");

    // Center meter bridge plate
    const auto bridge = scaledRect (448, 68, 64, 152).toFloat();
    g.setColour (juce::Colour (Solis::UI::Palette::bezelDark));
    g.fillRoundedRectangle (bridge, 6.0f);
    g.setColour (juce::Colour (Solis::UI::Palette::bayBorder));
    g.drawRoundedRectangle (bridge.reduced (0.5f), 6.0f, 1.0f);

    g.setColour (juce::Colour (Solis::UI::Palette::brassAccent).withAlpha (0.9f));
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText ("V76", bridge.withHeight (bridge.getHeight() * 0.45f).toNearestInt(), juce::Justification::centred, false);
    g.setColour (juce::Colour (Solis::UI::Palette::silkMuted));
    g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::plain)));
    g.drawText ("CLASS A\nTUBE",
                bridge.withTrimmedTop (bridge.getHeight() * 0.38f).toNearestInt(),
                juce::Justification::centred, false);
}

void SolisAudioProcessorEditor::resized()
{
    // Header
    modelBox.setBounds      (scaledRect (214, 13, 114, 30));
    presetPrevBtn.setBounds (scaledRect (342, 14, 24,  28));
    presetBox.setBounds     (scaledRect (369, 14, 152, 28));
    presetNextBtn.setBounds (scaledRect (524, 14, 24,  28));
    presetSaveBtn.setBounds (scaledRect (554, 14, 48,  28));
    bypassBtn.setBounds     (scaledRect (616, 14, 72,  28));
    deltaBtn.setBounds      (scaledRect (696, 14, 66,  28));
    osBadgeLabel.setBounds  (scaledRect (770, 14, 108, 28));
    settingsBtn.setBounds   (scaledRect (886, 14, 50,  28));

    // VU meters
    vuInMeter.setBounds  (scaledRect (24,  68, 412, 152));
    vuOutMeter.setBounds (scaledRect (524, 68, 412, 152));

    // Bay 1: Input
    inTrimLabel.setBounds          (scaledRect (40,  260, 186, 14));
    inTrimSlider.setBounds         (scaledRect (78,  274, 110, 106));
    inModeLabel.setBounds          (scaledRect (40,  380, 186, 13));
    inModeBox.setBounds            (scaledRect (40,  394, 186, 26));
    inPadLabel.setBounds           (scaledRect (40,  420, 186, 13));
    inPadBox.setBounds             (scaledRect (40,  434, 186, 26));
    polarityBtn.setBounds          (scaledRect (40,  474, 88,  28));
    inputFixedFiltersBtn.setBounds (scaledRect (138, 474, 88,  28));

    // Bay 2: Passive EQ & Core
    lowCutLabel.setBounds       (scaledRect (270, 260, 106, 13));
    lowCutBox.setBounds         (scaledRect (270, 274, 106, 26));
    lowCutInfoLabel.setBounds   (scaledRect (270, 303, 106, 16));
    highCutLabel.setBounds      (scaledRect (386, 260, 106, 13));
    highCutBox.setBounds        (scaledRect (386, 274, 106, 26));
    inductorCoreLabel.setBounds (scaledRect (270, 330, 222, 13));
    inductorCoreBox.setBounds   (scaledRect (270, 344, 222, 26));
    filterLocLabel.setBounds    (scaledRect (270, 382, 222, 13));
    filterLocBox.setBounds      (scaledRect (270, 396, 222, 26));
    dcBlockerLabel.setBounds    (scaledRect (270, 434, 222, 13));
    dcBlockerBox.setBounds      (scaledRect (270, 448, 222, 26));
    vuRefLabel.setBounds        (scaledRect (270, 476, 222, 13));
    vuRefSlider.setBounds       (scaledRect (270, 490, 222, 22));

    // Bay 3: Output & Mix
    outLevelLabel.setBounds    (scaledRect (536, 260, 186, 14));
    outLevelSlider.setBounds   (scaledRect (574, 274, 110, 106));
    mixLabel.setBounds         (scaledRect (536, 382, 186, 13));
    mixSlider.setBounds        (scaledRect (589, 396, 80,  82));
    safetyLimiterBtn.setBounds (scaledRect (536, 484, 186, 24));

    // Bay 4: Master / Stereo
    channelModeLabel.setBounds (scaledRect (766, 268, 154, 13));
    channelModeBox.setBounds   (scaledRect (766, 282, 154, 28));
    autoGainLabel.setBounds    (scaledRect (766, 332, 154, 13));
    autoGainBox.setBounds      (scaledRect (766, 346, 154, 28));
    osSummaryLabel.setBounds   (scaledRect (766, 404, 154, 92));

    // Oversampling popover
    settingsOverlay.setBounds  (scaledRect (590, 52, 346, 190));
}
