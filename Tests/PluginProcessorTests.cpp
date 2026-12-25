#include "Parameters/ParameterIDs.h"
#include "Plugin/PluginProcessor.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <cmath>
#include <cstdio>

namespace
{
    void setParamPlain (SolisAudioProcessor& proc, const char* paramID, float plainValue)
    {
        if (auto* param = proc.getAPVTS().getParameter (paramID))
        {
            const float norm = juce::jlimit (0.0f, 1.0f, param->convertTo0to1 (plainValue));
            param->setValueNotifyingHost (norm);
        }
    }

    float getParamRaw (const SolisAudioProcessor& proc, const char* paramID) noexcept
    {
        if (const auto* raw = proc.getAPVTS().getRawParameterValue (paramID))
            return raw->load (std::memory_order_relaxed);
        return 0.0f;
    }

    template <typename SampleType>
    bool bufferIsFinite (const juce::AudioBuffer<SampleType>& buf) noexcept
    {
        for (int ch = 0; ch < buf.getNumChannels(); ++ch)
        {
            const auto* data = buf.getReadPointer (ch);
            for (int i = 0; i < buf.getNumSamples(); ++i)
                if (!std::isfinite (data[i]))
                    return false;
        }
        return true;
    }

    juce::AudioProcessor::BusesLayout makeLayout (juce::AudioChannelSet inSet,
                                                  juce::AudioChannelSet outSet)
    {
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add (std::move (inSet));
        layout.outputBuses.add (std::move (outSet));
        return layout;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    bool ok = true;

    {
        SolisAudioProcessor proc;

        // 1. Bus layout validation
        const bool stereoOk = proc.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::stereo(),
                                                                       juce::AudioChannelSet::stereo()));
        const bool monoOk   = proc.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::mono(),
                                                                       juce::AudioChannelSet::mono()));
        const bool mismatch = proc.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::mono(),
                                                                       juce::AudioChannelSet::stereo()));
        const bool quad     = proc.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::quadraphonic(),
                                                                       juce::AudioChannelSet::quadraphonic()));
        const bool busCheck = stereoOk && monoOk && !mismatch && !quad;
        std::printf ("Bus layouts: ok=%s\n", busCheck ? "yes" : "NO");
        ok &= busCheck;

        // 2. Bypass parameter exposure
        const bool bypassExposed = (proc.getBypassParameter() != nullptr);
        std::printf ("Bypass parameter exposed: %s\n", bypassExposed ? "yes" : "NO");
        ok &= bypassExposed;

        // 3. Prepare & processBlock (float + double, RT + offline)
        proc.prepareToPlay (48000.0, 256);
        juce::MidiBuffer midi;

        juce::AudioBuffer<float> bf (2, 256);
        juce::AudioBuffer<double> bd (2, 256);
        for (int i = 0; i < 256; ++i)
        {
            const double s = 0.2 * std::sin (2.0 * juce::MathConstants<double>::pi * 440.0 * static_cast<double> (i) / 48000.0);
            bf.setSample (0, i, static_cast<float> (s));
            bf.setSample (1, i, static_cast<float> (s));
            bd.setSample (0, i, s);
            bd.setSample (1, i, s);
        }

        proc.setNonRealtime (false);
        proc.processBlock (bf, midi);
        proc.setNonRealtime (true);
        proc.processBlock (bd, midi);
        proc.setNonRealtime (false);

        const bool audioOk = bufferIsFinite (bf) && bufferIsFinite (bd);
        std::printf ("processBlock float/double: ok=%s  latency=%d\n",
                     audioOk ? "yes" : "NO", proc.getLatencySamples());
        ok &= audioOk;

        // 4. Factory presets sweep & bounds
        const int numPrograms = proc.getNumPrograms();
        bool presetsOk = (numPrograms == 10);
        for (int i = 0; i < numPrograms; ++i)
        {
            proc.setCurrentProgram (i);
            const auto name = proc.getProgramName (i);
            presetsOk &= (proc.getCurrentProgram() == i) && name.isNotEmpty();

            juce::AudioBuffer<float> pBuf (2, 128);
            pBuf.clear();
            pBuf.setSample (0, 0, 0.25f);
            pBuf.setSample (1, 0, -0.25f);
            proc.processBlock (pBuf, midi);
            presetsOk &= bufferIsFinite (pBuf);
        }
        std::printf ("Factory presets (%d): ok=%s\n", numPrograms, presetsOk ? "yes" : "NO");
        ok &= presetsOk;

        // 5. Processor state round-trip (APVTS + oversampling + preset index)
        proc.setCurrentProgram (3);
        setParamPlain (proc, Solis::ParamIDs::inputTrimDb,   11.5f);
        setParamPlain (proc, Solis::ParamIDs::outputLevelDb, -3.25f);
        setParamPlain (proc, Solis::ParamIDs::mixPercent,    65.0f);
        setParamPlain (proc, Solis::ParamIDs::safetyLimiter, 1.0f);
        proc.setOversamplingSettings (4, 1, 1);

        juce::MemoryBlock stateBlob;
        proc.getStateInformation (stateBlob);

        SolisAudioProcessor restored;
        restored.setStateInformation (stateBlob.getData(), static_cast<int> (stateBlob.getSize()));

        const bool stateOk =
            stateBlob.getSize() > 0
            && std::abs (getParamRaw (restored, Solis::ParamIDs::inputTrimDb)   - 11.5f)  < 0.05f
            && std::abs (getParamRaw (restored, Solis::ParamIDs::outputLevelDb) - (-3.25f)) < 0.05f
            && std::abs (getParamRaw (restored, Solis::ParamIDs::mixPercent)    - 65.0f)  < 0.1f
            && (getParamRaw (restored, Solis::ParamIDs::safetyLimiter) > 0.5f)
            && restored.getOsFactorRtIdx()      == 4
            && restored.getOsFactorOfflineIdx() == 1
            && restored.getOsFilterTypeIdx()    == 1
            && restored.getCurrentProgram()     == 3;
        std::printf ("State round-trip: ok=%s\n", stateOk ? "yes" : "NO");
        ok &= stateOk;

        // 6. Corrupted / empty state resilience
        const char garbage[] = "NOT_VALID_XML";
        restored.setStateInformation (nullptr, 0);
        restored.setStateInformation (garbage, static_cast<int> (sizeof (garbage)));
        const bool resilientOk = (restored.getOsFactorRtIdx() == 4)
                              && std::abs (getParamRaw (restored, Solis::ParamIDs::inputTrimDb) - 11.5f) < 0.05f;
        std::printf ("Corrupted state resilience: ok=%s\n", resilientOk ? "yes" : "NO");
        ok &= resilientOk;

        // 7. User preset file (.solispreset) round-trip + invalid file handling
        const auto tmpDir  = juce::File::getSpecialLocation (juce::File::tempDirectory);
        const auto tmpFile = tmpDir.getChildFile ("solis_test_preset.solispreset");
        const auto badFile = tmpDir.getChildFile ("solis_bad_preset.solispreset");
        tmpFile.deleteFile();
        badFile.deleteFile();

        const bool saved = proc.saveUserPreset (tmpFile);
        SolisAudioProcessor loader;
        const bool loaded = saved && loader.loadUserPreset (tmpFile);
        const bool userPresetOk =
            loaded
            && loader.getPresetManager().getCurrentPresetIndex() == -1
            && loader.getOsFactorRtIdx()      == 4
            && loader.getOsFactorOfflineIdx() == 1
            && loader.getOsFilterTypeIdx()    == 1
            && std::abs (getParamRaw (loader, Solis::ParamIDs::inputTrimDb) - 11.5f) < 0.05f;

        badFile.replaceWithText ("<WRONG_ROOT/>");
        const bool rejectsBad     = !loader.loadUserPreset (badFile);
        const bool rejectsMissing = !loader.loadUserPreset (tmpDir.getChildFile ("does_not_exist_12345.solispreset"));

        tmpFile.deleteFile();
        badFile.deleteFile();

        std::printf ("User preset round-trip: ok=%s  rejectsBad=%s  rejectsMissing=%s\n",
                     userPresetOk ? "yes" : "NO",
                     rejectsBad ? "yes" : "NO",
                     rejectsMissing ? "yes" : "NO");
        ok &= (userPresetOk && rejectsBad && rejectsMissing);

        proc.releaseResources();
    }

    std::printf ("PluginProcessorTests: %s\n", ok ? "ALL PASSED" : "FAILED");
    return ok ? 0 : 1;
}
