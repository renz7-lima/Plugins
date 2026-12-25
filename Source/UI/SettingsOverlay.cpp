#include "UI/SettingsOverlay.h"

#include "Plugin/PluginProcessor.h"
#include "UI/SolisLookAndFeel.h"

namespace Solis::UI
{
    namespace
    {
        void populateFactorBox (juce::ComboBox& box)
        {
            box.clear (juce::dontSendNotification);
            box.addItem ("1x (Bypass)", 1);
            box.addItem ("2x",          2);
            box.addItem ("4x",          3);
            box.addItem ("8x",          4);
            box.addItem ("16x",         5);
        }
    }

    SettingsOverlay::SettingsOverlay (SolisAudioProcessor& processorRef)
        : processor (processorRef)
    {
        titleLabel.setText ("OVERSAMPLING ENGINE", juce::dontSendNotification);
        titleLabel.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        titleLabel.setColour (juce::Label::textColourId, juce::Colour (Palette::brassAccent));
        addAndMakeVisible (titleLabel);

        closeBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (Palette::bezelDark));
        closeBtn.onClick = [this]
        {
            if (onCloseRequested)
                onCloseRequested();
        };
        addAndMakeVisible (closeBtn);

        auto setupCaption = [this] (juce::Label& lbl, const juce::String& text)
        {
            lbl.setText (text, juce::dontSendNotification);
            lbl.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::plain)));
            lbl.setColour (juce::Label::textColourId, juce::Colour (Palette::silkMuted));
            addAndMakeVisible (lbl);
        };

        setupCaption (rtLabel,      "Realtime Factor");
        setupCaption (offlineLabel, "Offline / Render");
        setupCaption (filterLabel,  "Filter Topology");

        populateFactorBox (rtFactorBox);
        populateFactorBox (offlineFactorBox);

        filterTypeBox.addItem ("FIR Linear-Phase (Equiripple)", 1);
        filterTypeBox.addItem ("IIR Min-Phase (Polyphase)",     2);

        rtFactorBox.onChange      = [this] { pushSettingsToProcessor(); };
        offlineFactorBox.onChange = [this] { pushSettingsToProcessor(); };
        filterTypeBox.onChange    = [this] { pushSettingsToProcessor(); };

        addAndMakeVisible (rtFactorBox);
        addAndMakeVisible (offlineFactorBox);
        addAndMakeVisible (filterTypeBox);

        statusLabel.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        statusLabel.setColour (juce::Label::textColourId, juce::Colour (Palette::silkCream));
        statusLabel.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (statusLabel);

        syncFromProcessor();
        refreshStatus();
    }

    void SettingsOverlay::syncFromProcessor()
    {
        rtFactorBox.setSelectedItemIndex      (processor.getOsFactorRtIdx(),      juce::dontSendNotification);
        offlineFactorBox.setSelectedItemIndex (processor.getOsFactorOfflineIdx(), juce::dontSendNotification);
        filterTypeBox.setSelectedItemIndex    (processor.getOsFilterTypeIdx(),    juce::dontSendNotification);
        refreshStatus();
    }

    void SettingsOverlay::pushSettingsToProcessor() noexcept
    {
        processor.setOversamplingSettings (
            rtFactorBox.getSelectedItemIndex(),
            offlineFactorBox.getSelectedItemIndex(),
            filterTypeBox.getSelectedItemIndex());
        refreshStatus();
    }

    void SettingsOverlay::refreshStatus()
    {
        const auto& meters = processor.getMeterBridge();
        const int factor  = meters.activeOsFactor.load (std::memory_order_relaxed);
        const int latency = meters.latencySamples.load (std::memory_order_relaxed);

        statusLabel.setText ("ACTIVE: " + juce::String (factor) + "x   |   LATENCY: "
                                 + juce::String (latency) + " smp",
                             juce::dontSendNotification);
    }

    void SettingsOverlay::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();
        g.setColour (juce::Colour (Palette::headerBg).withAlpha (0.98f));
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (juce::Colour (Palette::brassAccent).withAlpha (0.85f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.2f);
        g.setColour (juce::Colour (Palette::bayBorder));
        g.drawHorizontalLine (36, 12.0f, bounds.getRight() - 12.0f);
    }

    void SettingsOverlay::resized()
    {
        titleLabel.setBounds (14, 8, 220, 22);
        closeBtn.setBounds   (getWidth() - 72, 8, 58, 22);

        const int lblX = 14;
        const int lblW = 112;
        const int boxX = 130;
        const int boxW = getWidth() - boxX - 14;

        rtLabel.setBounds          (lblX, 48,  lblW, 24);
        rtFactorBox.setBounds      (boxX, 48,  boxW, 24);

        offlineLabel.setBounds     (lblX, 82,  lblW, 24);
        offlineFactorBox.setBounds (boxX, 82,  boxW, 24);

        filterLabel.setBounds      (lblX, 116, lblW, 24);
        filterTypeBox.setBounds    (boxX, 116, boxW, 24);

        statusLabel.setBounds      (14, 152, getWidth() - 28, 24);
    }
}
