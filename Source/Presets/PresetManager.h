#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include <array>

namespace Solis::Presets
{
    struct FactoryPreset
    {
        const char* name;
        int   v76Model;
        int   inputMode;
        int   inputPad;
        float inputTrimDb;
        bool  polarityInvert;
        float vuRefDbfs;
        bool  inputFixedFilters;
        int   highCut;
        int   lowCut;
        int   inductorCore;
        int   filterLocation;
        int   channelMode;
        float mixPercent;
        int   dcBlockerHz;
        float outputLevelDb;
        int   autoGainMode;
        bool  safetyLimiter;
    };

    class PresetManager
    {
    public:
        static constexpr int kNumFactoryPresets = 10;

        explicit PresetManager (juce::AudioProcessorValueTreeState& stateRef);

        int getNumFactoryPresets() const noexcept { return kNumFactoryPresets; }
        juce::String getFactoryPresetName (int index) const;
        juce::String getActivePresetName() const;
        int getCurrentPresetIndex() const noexcept { return currentIndex; }
        void setCurrentPresetIndex (int index) noexcept { currentIndex = index; }

        void applyFactoryPreset (int index);

        juce::File getUserPresetsDirectory() const;
        bool savePresetToFile (const juce::File& file,
                               int osFactorRt,
                               int osFactorOffline,
                               int osFilterType) const;
        bool loadPresetFromFile (const juce::File& file,
                                 int& outOsFactorRt,
                                 int& outOsFactorOffline,
                                 int& outOsFilterType);

    private:
        static const std::array<FactoryPreset, kNumFactoryPresets>& getFactoryPresets() noexcept;
        void setParamPlain (const char* paramID, float plainValue) const;

        juce::AudioProcessorValueTreeState& apvts;
        int          currentIndex    = 0;
        juce::String currentUserName;
    };
}
