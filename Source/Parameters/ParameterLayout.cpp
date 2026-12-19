#include "Parameters/ParameterLayout.h"

#include "Parameters/ModelSpecs.h"
#include "Parameters/ParameterIDs.h"

#include <memory>

namespace
{
    juce::ParameterID makeID (const char* rawId, int versionHint = 1)
    {
        return juce::ParameterID { rawId, versionHint };
    }

    juce::AudioParameterFloatAttributes makeDbAttributes (bool allowMute = false)
    {
        return juce::AudioParameterFloatAttributes {}
            .withLabel ("dB")
            .withStringFromValueFunction ([allowMute] (float value, int /*maxLen*/) -> juce::String
            {
                if (allowMute && value <= Solis::kOutputMuteFloorDb + 0.05f)
                    return "-inf";

                return juce::String (value, 1);
            })
            .withValueFromStringFunction ([allowMute] (const juce::String& text) -> float
            {
                const auto trimmed = text.trim();
                if (allowMute && (trimmed.containsIgnoreCase ("inf") || trimmed.equalsIgnoreCase ("mute")))
                    return Solis::kOutputMuteFloorDb;

                return trimmed.getFloatValue();
            });
    }

    juce::AudioParameterFloatAttributes makeUnitAttributes (const char* unit, int decimals = 1)
    {
        return juce::AudioParameterFloatAttributes {}
            .withLabel (unit)
            .withStringFromValueFunction ([decimals] (float value, int /*maxLen*/) -> juce::String
            {
                return juce::String (value, decimals);
            });
    }

    juce::StringArray makeGainStepChoices()
    {
        juce::StringArray choices;
        for (const float stepDb : Solis::kV76GainStepsDb)
            choices.add (juce::String (stepDb, 0) + " dB");
        return choices;
    }
}

namespace Solis
{
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        // 1. Header
        layout.add (std::make_unique<juce::AudioParameterBool> (
            makeID (ParamIDs::bypass), "Bypass", false));
        layout.add (std::make_unique<juce::AudioParameterBool> (
            makeID (ParamIDs::deltaListen), "Delta Listen", false));

        // 2. Input Stage
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::v76Model), "V76 Model",
            juce::StringArray { "V76/80", "V76/120", "V76/M", "V76/S" },
            static_cast<int> (V76Model::V76_80)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::inputMode), "Input Mode",
            juce::StringArray { "Line", "Mic" },
            static_cast<int> (InputMode::Mic)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::inputPad), "Input Pad",
            juce::StringArray { "Off", "-20 dB", "-28 dB" },
            static_cast<int> (InputPad::Off)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::inputTrimDb), "Input Trim",
            juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
            0.0f, makeDbAttributes()));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::inputLoad), "Input Load",
            juce::StringArray { "Low-Z", "Hi-Z", "10 kOhm" },
            static_cast<int> (InputLoad::LowZ)));

        layout.add (std::make_unique<juce::AudioParameterBool> (
            makeID (ParamIDs::polarityInvert), "Polarity 180", false));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::vuRefDbfs), "0 VU Reference",
            juce::NormalisableRange<float> (-24.0f, -10.0f, 0.5f),
            -18.0f, makeUnitAttributes ("dBFS", 1)));

        // 3. Tubes & Preamp
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::gainMode), "Gain Mode",
            juce::StringArray { "Stepped", "Continuous", "1 dB Fine" },
            static_cast<int> (GainMode::Stepped)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::gainStep), "Gain Step",
            makeGainStepChoices(), kDefaultGainStepIndex));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::gainDb), "Gain",
            juce::NormalisableRange<float> (3.0f, 76.0f, 0.1f),
            kV76GainStepsDb[static_cast<std::size_t> (kDefaultGainStepIndex)],
            makeDbAttributes()));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::tubeBias), "Tube Bias",
            juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f),
            0.0f, makeUnitAttributes ("%", 1)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::tubeAging), "Tube Aging",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
            25.0f, makeUnitAttributes ("%", 1)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::bPlusVolts), "B+ Mains Voltage",
            juce::NormalisableRange<float> (209.0f, 231.0f, 0.1f),
            220.0f, makeUnitAttributes ("V", 1)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::supplySag), "Supply Sag",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
            100.0f, makeUnitAttributes ("%", 1)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::componentSpread), "Component Spread",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
            0.0f, makeUnitAttributes ("%", 1)));

        layout.add (std::make_unique<juce::AudioParameterBool> (
            makeID (ParamIDs::noiseEnabled), "Analog Noise", false));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::noiseLevelDb), "Noise Level",
            juce::NormalisableRange<float> (-120.0f, -40.0f, 0.5f),
            -90.0f, makeDbAttributes()));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::mainsFreq), "Mains Frequency",
            juce::StringArray { "50 Hz", "60 Hz" },
            static_cast<int> (MainsFreq::Hz50)));

        // 4. Transformers & Iron
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::coreMode), "Magnetic Core Model",
            juce::StringArray { "Gyrator-Capacitor", "Frohlich", "Linear" },
            static_cast<int> (CoreMode::GyratorCapacitor)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::inIronDrive), "Input Iron Drive",
            juce::NormalisableRange<float> (0.0f, 200.0f, 0.5f),
            100.0f, makeUnitAttributes ("%", 1)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::outIronDrive), "Output Iron Drive",
            juce::NormalisableRange<float> (0.0f, 200.0f, 0.5f),
            100.0f, makeUnitAttributes ("%", 1)));

        layout.add (std::make_unique<juce::AudioParameterBool> (
            makeID (ParamIDs::ironDriveLink), "Iron Drive Link", true));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::chokeDamping), "Choke Damping",
            juce::NormalisableRange<float> (0.0f, 200.0f, 0.5f),
            100.0f, makeUnitAttributes ("%", 1)));

        layout.add (std::make_unique<juce::AudioParameterBool> (
            makeID (ParamIDs::transformerOnly), "Transformer Only", false));

        // 5. Passive Filters
        layout.add (std::make_unique<juce::AudioParameterBool> (
            makeID (ParamIDs::inputFixedFilters), "Input Fixed Filters", true));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::highCut), "High-Cut",
            juce::StringArray { "Flat", "3 kHz", "8 kHz", "10 kHz", "12 kHz", "15 kHz" },
            static_cast<int> (HighCutOption::Flat)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::lowCut), "Low-Cut",
            juce::StringArray { "Flat", "Cut 1", "Cut 2", "Cut 1+2" },
            static_cast<int> (LowCutOption::Flat)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::inductorCore), "Inductor Core",
            juce::StringArray { "Ferrite", "Nickel-Iron" },
            static_cast<int> (InductorCore::Ferrite)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::filterLocation), "Filter Location",
            juce::StringArray { "Authentic Inter-Stage", "Post-Saturation" },
            static_cast<int> (FilterLocation::AuthenticInterStage)));

        // 6. Stereo / Routing / Mix
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::channelMode), "Channel Mode",
            juce::StringArray { "Stereo Linked", "Dual Mono", "Mid/Side" },
            static_cast<int> (ChannelMode::StereoLinked)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::mixPercent), "Mix",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
            100.0f, makeUnitAttributes ("%", 1)));

        layout.add (std::make_unique<juce::AudioParameterBool> (
            makeID (ParamIDs::dryPhaseMatch), "Dry Phase Match", false));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::dcBlockerHz), "DC Blocker",
            juce::StringArray { "Off", "5 Hz", "10 Hz", "20 Hz" },
            static_cast<int> (DCBlockerMode::Hz10)));

        // 7. Output & Auto-Gain
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            makeID (ParamIDs::outputLevelDb), "Output Level",
            juce::NormalisableRange<float> (kOutputMuteFloorDb, 12.0f, 0.1f),
            0.0f, makeDbAttributes (true)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::autoGainMode), "Auto-Gain Mode",
            juce::StringArray { "Off", "Static", "Dynamic RMS", "Lock Ref" },
            static_cast<int> (AutoGainMode::Static)));

        layout.add (std::make_unique<juce::AudioParameterBool> (
            makeID (ParamIDs::gainLevelLink), "Gain-Level Link", false));

        layout.add (std::make_unique<juce::AudioParameterBool> (
            makeID (ParamIDs::safetyLimiter), "Safety Limiter", false));

        // 8. Metering
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::meterSource), "Meter Source",
            juce::StringArray { "In", "Out" },
            static_cast<int> (MeterSource::Out)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            makeID (ParamIDs::meterMode), "Meter Mode",
            juce::StringArray { "VU Mono", "VU Dual L/R", "THD", "Iron Flux" },
            static_cast<int> (MeterMode::VUMono)));

        return layout;
    }
}
