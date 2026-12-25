#include "Presets/PresetManager.h"

#include "Parameters/ParameterIDs.h"

#include <algorithm>

namespace Solis::Presets
{
    const std::array<FactoryPreset, PresetManager::kNumFactoryPresets>& PresetManager::getFactoryPresets() noexcept
    {
        static constexpr std::array<FactoryPreset, kNumFactoryPresets> kPresets {{
            // name,                      mdl, inM, pad, trim,  pol,   vuRef, fixF, hiC, loC, core, loc, chM, mix,   dc,  out,  autoG, lim
            { "Init - V76/80 Clean",       0,   0,   0,   0.0f,  false, -18.0f, true, 0,   0,   0,    0,   0,   100.0f, 2,  0.0f, 0,     false },
            { "Vocal Silk (V76/80)",       0,   0,   0,   4.5f,  false, -18.0f, true, 0,   1,   1,    0,   0,   100.0f, 2, -1.5f, 1,     false },
            { "Broadcast Vocal (V76/120)", 1,   0,   0,   6.0f,  false, -18.0f, true, 4,   1,   0,    0,   0,   100.0f, 2, -2.0f, 1,     true  },
            { "Warm Bass DI (Ni-Fe)",      0,   1,   0,   8.0f,  false, -18.0f, true, 3,   0,   1,    0,   0,   100.0f, 1, -2.5f, 1,     false },
            { "Drum Bus Glue",             0,   1,   0,   9.0f,  false, -14.0f, false,5,   1,   1,    0,   0,   72.0f,  2, -1.0f, 1,     true  },
            { "Acoustic Air (V76/S)",      2,   0,   0,   3.0f,  false, -18.0f, true, 0,   1,   1,    0,   0,   100.0f, 2, -1.0f, 0,     false },
            { "Clean Master (V76/M)",      3,   1,   0,   2.0f,  false, -18.0f, false,0,   0,   0,    0,   0,   100.0f, 1, -1.0f, 2,     false },
            { "Hot Tube Drive",            0,   0,   0,   14.0f, false, -14.0f, true, 4,   1,   1,    0,   0,   100.0f, 3, -6.0f, 1,     true  },
            { "Vintage Radio Band",        1,   0,   0,   10.0f, false, -18.0f, true, 1,   3,   0,    0,   0,   100.0f, 3, -2.0f, 0,     true  },
            { "Parallel Crunch",           0,   0,   0,   16.0f, false, -14.0f, true, 3,   2,   1,    0,   0,   42.0f,  2, -1.5f, 0,     true  }
        }};
        return kPresets;
    }

    PresetManager::PresetManager (juce::AudioProcessorValueTreeState& stateRef)
        : apvts (stateRef)
    {
    }

    juce::String PresetManager::getFactoryPresetName (int index) const
    {
        const auto& presets = getFactoryPresets();
        const int safeIdx = std::clamp (index, 0, kNumFactoryPresets - 1);
        return juce::String (presets[static_cast<std::size_t> (safeIdx)].name);
    }

    juce::String PresetManager::getActivePresetName() const
    {
        if (currentIndex >= 0 && currentIndex < kNumFactoryPresets)
            return getFactoryPresetName (currentIndex);

        return currentUserName.isNotEmpty() ? currentUserName : juce::String ("Custom");
    }

    void PresetManager::setParamPlain (const char* paramID, float plainValue) const
    {
        if (auto* param = apvts.getParameter (paramID))
        {
            const float norm = juce::jlimit (0.0f, 1.0f, param->convertTo0to1 (plainValue));
            param->beginChangeGesture();
            param->setValueNotifyingHost (norm);
            param->endChangeGesture();
        }
    }

    void PresetManager::applyFactoryPreset (int index)
    {
        const auto& presets = getFactoryPresets();
        const int safeIdx = std::clamp (index, 0, kNumFactoryPresets - 1);
        const auto& p = presets[static_cast<std::size_t> (safeIdx)];

        setParamPlain (Solis::ParamIDs::bypass,            0.0f);
        setParamPlain (Solis::ParamIDs::deltaListen,       0.0f);
        setParamPlain (Solis::ParamIDs::v76Model,          static_cast<float> (p.v76Model));
        setParamPlain (Solis::ParamIDs::inputMode,         static_cast<float> (p.inputMode));
        setParamPlain (Solis::ParamIDs::inputPad,          static_cast<float> (p.inputPad));
        setParamPlain (Solis::ParamIDs::inputTrimDb,       p.inputTrimDb);
        setParamPlain (Solis::ParamIDs::polarityInvert,    p.polarityInvert ? 1.0f : 0.0f);
        setParamPlain (Solis::ParamIDs::vuRefDbfs,         p.vuRefDbfs);
        setParamPlain (Solis::ParamIDs::inputFixedFilters, p.inputFixedFilters ? 1.0f : 0.0f);
        setParamPlain (Solis::ParamIDs::highCut,           static_cast<float> (p.highCut));
        setParamPlain (Solis::ParamIDs::lowCut,            static_cast<float> (p.lowCut));
        setParamPlain (Solis::ParamIDs::inductorCore,      static_cast<float> (p.inductorCore));
        setParamPlain (Solis::ParamIDs::filterLocation,    static_cast<float> (p.filterLocation));
        setParamPlain (Solis::ParamIDs::channelMode,       static_cast<float> (p.channelMode));
        setParamPlain (Solis::ParamIDs::mixPercent,        p.mixPercent);
        setParamPlain (Solis::ParamIDs::dcBlockerHz,       static_cast<float> (p.dcBlockerHz));
        setParamPlain (Solis::ParamIDs::outputLevelDb,     p.outputLevelDb);
        setParamPlain (Solis::ParamIDs::autoGainMode,      static_cast<float> (p.autoGainMode));
        setParamPlain (Solis::ParamIDs::safetyLimiter,     p.safetyLimiter ? 1.0f : 0.0f);

        currentIndex = safeIdx;
        currentUserName.clear();
    }

    juce::File PresetManager::getUserPresetsDirectory() const
    {
       #if JUCE_MAC
        auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                       .getChildFile ("Audio/Presets/Kronoson/Solis");
       #else
        auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                       .getChildFile ("Kronoson/Solis/Presets");
       #endif
        if (!dir.exists())
            dir.createDirectory();
        return dir;
    }

    bool PresetManager::savePresetToFile (const juce::File& file,
                                          int osFactorRt,
                                          int osFactorOffline,
                                          int osFilterType) const
    {
        auto target = file.hasFileExtension (".solispreset")
                        ? file
                        : file.withFileExtension (".solispreset");

        juce::ValueTree root ("SOLIS_PRESET");
        root.setProperty ("version", 1, nullptr);
        root.setProperty ("name", target.getFileNameWithoutExtension(), nullptr);
        root.addChild (apvts.copyState(), -1, nullptr);

        juce::ValueTree settings ("SETTINGS");
        settings.setProperty (Solis::SettingIDs::osFactorRt,      std::clamp (osFactorRt,      0, 4), nullptr);
        settings.setProperty (Solis::SettingIDs::osFactorOffline, std::clamp (osFactorOffline, 0, 4), nullptr);
        settings.setProperty (Solis::SettingIDs::osFilterType,    std::clamp (osFilterType,    0, 1), nullptr);
        root.addChild (settings, -1, nullptr);

        if (auto xml = root.createXml())
            return xml->writeTo (target);

        return false;
    }

    bool PresetManager::loadPresetFromFile (const juce::File& file,
                                            int& outOsFactorRt,
                                            int& outOsFactorOffline,
                                            int& outOsFilterType)
    {
        if (!file.existsAsFile())
            return false;

        auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr || !xml->hasTagName ("SOLIS_PRESET"))
            return false;

        auto root = juce::ValueTree::fromXml (*xml);
        if (!root.isValid())
            return false;

        auto paramsTree = root.getChildWithName (apvts.state.getType());
        if (!paramsTree.isValid())
            return false;

        if (auto settings = root.getChildWithName ("SETTINGS"); settings.isValid())
        {
            outOsFactorRt      = std::clamp (static_cast<int> (settings.getProperty (Solis::SettingIDs::osFactorRt,      outOsFactorRt)),      0, 4);
            outOsFactorOffline = std::clamp (static_cast<int> (settings.getProperty (Solis::SettingIDs::osFactorOffline, outOsFactorOffline)), 0, 4);
            outOsFilterType    = std::clamp (static_cast<int> (settings.getProperty (Solis::SettingIDs::osFilterType,    outOsFilterType)),    0, 1);
        }

        apvts.replaceState (paramsTree.createCopy());
        currentIndex    = -1;
        currentUserName = root.getProperty ("name", file.getFileNameWithoutExtension()).toString();
        return true;
    }
}
