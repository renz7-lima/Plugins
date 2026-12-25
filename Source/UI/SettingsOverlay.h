#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

class SolisAudioProcessor;

namespace Solis::UI
{
    class SettingsOverlay final : public juce::Component
    {
    public:
        explicit SettingsOverlay (SolisAudioProcessor& processorRef);

        void syncFromProcessor();
        void refreshStatus();

        void paint (juce::Graphics& g) override;
        void resized() override;

        std::function<void()> onCloseRequested;

    private:
        void pushSettingsToProcessor() noexcept;

        SolisAudioProcessor& processor;

        juce::Label titleLabel;
        juce::TextButton closeBtn { "CLOSE" };

        juce::Label rtLabel;
        juce::ComboBox rtFactorBox;

        juce::Label offlineLabel;
        juce::ComboBox offlineFactorBox;

        juce::Label filterLabel;
        juce::ComboBox filterTypeBox;

        juce::Label statusLabel;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SettingsOverlay)
    };
}
