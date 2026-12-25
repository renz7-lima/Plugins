#include "DSP/Core/MathUtils.h"
#include "DSP/Engine/SolisDSPChain.h"
#include "Parameters/ModelSpecs.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace
{
    Solis::DSP::ProcessParams makeDefaultParams() noexcept
    {
        Solis::DSP::ProcessParams p;
        p.bypass             = false;
        p.deltaListen        = false;
        p.v76Model           = Solis::V76Model::V76_M;
        p.inputMode          = Solis::InputMode::Mic;
        p.inputPad           = Solis::InputPad::Off;
        p.inputTrimDb        = 0.0;
        p.polarityInv        = false;
        p.vuRefDbfs          = -18.0;
        p.inputFixedFilters  = false;
        p.highCut            = Solis::HighCutOption::Flat;
        p.lowCut             = Solis::LowCutOption::Flat;
        p.inductorCore       = Solis::InductorCore::Ferrite;
        p.filterLocation     = Solis::FilterLocation::AuthenticInterStage;
        p.channelMode        = Solis::ChannelMode::StereoLinked;
        p.mixPercent         = 100.0;
        p.dcBlockerMode      = Solis::DCBlockerMode::Off;
        p.outputLevelDb      = 0.0;
        p.autoGainMode       = Solis::AutoGainMode::Static;
        p.safetyLimiter      = false;
        p.osFactorRtIdx      = 0;
        p.osFactorOfflineIdx = 2;
        p.osFilterTypeIdx    = 0;
        p.osMaxQuality       = true;
        return p;
    }

    template <typename SampleType>
    void processInBlocks (Solis::DSP::SolisDSPChain& chain,
                          juce::AudioBuffer<SampleType>& buffer,
                          const Solis::DSP::ProcessParams& params,
                          int blockSize,
                          bool isNonRealtime = false)
    {
        const int numCh    = buffer.getNumChannels();
        const int totalLen = buffer.getNumSamples();
        juce::AudioBuffer<SampleType> slice (numCh, blockSize);

        for (int offset = 0; offset < totalLen; offset += blockSize)
        {
            const int n = std::min (blockSize, totalLen - offset);
            slice.setSize (numCh, n, false, false, true);
            for (int ch = 0; ch < numCh; ++ch)
                slice.copyFrom (ch, 0, buffer, ch, offset, n);

            chain.process (slice, params, isNonRealtime);

            for (int ch = 0; ch < numCh; ++ch)
                buffer.copyFrom (ch, offset, slice, ch, 0, n);
        }
    }

    int findPeakIndex (const juce::AudioBuffer<double>& buf, int ch = 0) noexcept
    {
        const auto* ptr = buf.getReadPointer (ch);
        int bestIdx = 0;
        double bestVal = -1.0;
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const double v = std::abs (ptr[i]);
            if (v > bestVal)
            {
                bestVal = v;
                bestIdx = i;
            }
        }
        return bestIdx;
    }

    bool allFinite (const juce::AudioBuffer<double>& buf) noexcept
    {
        for (int ch = 0; ch < buf.getNumChannels(); ++ch)
        {
            const auto* ptr = buf.getReadPointer (ch);
            for (int i = 0; i < buf.getNumSamples(); ++i)
                if (!std::isfinite (ptr[i]))
                    return false;
        }
        return true;
    }

    double rmsBetween (const juce::AudioBuffer<double>& buf, int start, int count, int ch = 0) noexcept
    {
        const auto* ptr = buf.getReadPointer (ch);
        double sum = 0.0;
        for (int i = 0; i < count; ++i)
        {
            const double s = ptr[start + i];
            sum += s * s;
        }
        return std::sqrt (sum / static_cast<double> (std::max (count, 1)));
    }
}

int main()
{
    juce::ScopedNoDenormals noDenormals;

    constexpr double kFs = 48000.0;
    constexpr int kMaxBlock = 256;
    bool ok = true;

    // 1. Latency alignment across 1x..16x and FIR / IIR
    for (int fType = 0; fType < 2; ++fType)
    {
        for (int osIdx = 0; osIdx <= 4; ++osIdx)
        {
            Solis::DSP::SolisDSPChain chain;
            chain.prepare (kFs, kMaxBlock, 2, true);

            auto p = makeDefaultParams();
            p.bypass          = true;
            p.osFactorRtIdx   = osIdx;
            p.osFilterTypeIdx = fType;

            // Settle bypass smoother
            juce::AudioBuffer<double> warmup (2, 12000);
            warmup.clear();
            processInBlocks (chain, warmup, p, 128);

            const int reported = chain.getLatencyInSamples();
            juce::AudioBuffer<double> imp (2, 1024);
            imp.clear();
            imp.setSample (0, 16, 0.5);
            imp.setSample (1, 16, 0.5);
            processInBlocks (chain, imp, p, 128);

            const int peakIdx = findPeakIndex (imp, 0);
            const bool aligned = (peakIdx == 16 + reported) && allFinite (imp);
            std::printf ("Latency[f=%d os=%dx]: reported=%d measured=%d ok=%s\n",
                         fType, chain.getActiveOversamplingFactor(), reported, peakIdx - 16,
                         aligned ? "yes" : "NO");
            ok &= aligned;
        }
    }

    // 2. Bypass null test (aligned by reported latency)
    {
        Solis::DSP::SolisDSPChain chain;
        chain.prepare (kFs, kMaxBlock, 2, true);
        auto p = makeDefaultParams();
        p.v76Model          = Solis::V76Model::V76_80;
        p.bypass            = true;
        p.osFactorRtIdx     = 2;
        p.osFilterTypeIdx   = 0;
        p.inputTrimDb       = 12.0;

        juce::AudioBuffer<double> buf (2, 20000);
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const double s = 0.25 * std::sin (Solis::DSP::kTwoPi * 440.0 * static_cast<double> (i) / kFs);
            buf.setSample (0, i, s);
            buf.setSample (1, i, s * 0.8);
        }
        auto orig = buf;
        processInBlocks (chain, buf, p, 256);

        const int lat = chain.getLatencyInSamples();
        double maxErr = 0.0;
        for (int i = 16000; i < 19500; ++i)
        {
            const double e0 = std::abs (buf.getSample (0, i) - orig.getSample (0, i - lat));
            const double e1 = std::abs (buf.getSample (1, i) - orig.getSample (1, i - lat));
            maxErr = std::max (maxErr, std::max (e0, e1));
        }
        const double errDb = Solis::DSP::gainToDb (maxErr, -160.0);
        std::printf ("Bypass null residual: %.2f dB\n", errDb);
        ok &= (errDb < -100.0);
    }

    // 3. Delta listen == (wet - dry) & Mix 0% == bypass
    {
        auto buildSine = [] (int len)
        {
            juce::AudioBuffer<double> b (2, len);
            for (int i = 0; i < len; ++i)
            {
                const double s = 0.35 * std::sin (Solis::DSP::kTwoPi * 300.0 * static_cast<double> (i) / kFs);
                b.setSample (0, i, s);
                b.setSample (1, i, s);
            }
            return b;
        };

        auto pBase = makeDefaultParams();
        pBase.v76Model      = Solis::V76Model::V76_80;
        pBase.inputTrimDb   = 6.0;
        pBase.osFactorRtIdx = 1;

        auto pDry = pBase;
        pDry.bypass = true;

        auto pDelta = pBase;
        pDelta.deltaListen = true;

        auto pMix0 = pBase;
        pMix0.mixPercent = 0.0;

        const int len = 24000;
        auto bufWet   = buildSine (len);
        auto bufDry   = buildSine (len);
        auto bufDelta = buildSine (len);
        auto bufMix0  = buildSine (len);

        Solis::DSP::SolisDSPChain cWet, cDry, cDelta, cMix0;
        cWet.prepare   (kFs, kMaxBlock, 2, true);
        cDry.prepare   (kFs, kMaxBlock, 2, true);
        cDelta.prepare (kFs, kMaxBlock, 2, true);
        cMix0.prepare  (kFs, kMaxBlock, 2, true);

        processInBlocks (cWet,   bufWet,   pBase,  128);
        processInBlocks (cDry,   bufDry,   pDry,   128);
        processInBlocks (cDelta, bufDelta, pDelta, 128);
        processInBlocks (cMix0,  bufMix0,  pMix0,  128);

        double maxDeltaErr = 0.0;
        double maxMix0Err  = 0.0;
        for (int i = 18000; i < 23000; ++i)
        {
            const double expected = bufWet.getSample (0, i) - bufDry.getSample (0, i);
            maxDeltaErr = std::max (maxDeltaErr, std::abs (bufDelta.getSample (0, i) - expected));
            maxMix0Err  = std::max (maxMix0Err,  std::abs (bufMix0.getSample  (0, i) - bufDry.getSample (0, i)));
        }
        std::printf ("Delta err=%.2e  Mix0 err=%.2e\n", maxDeltaErr, maxMix0Err);
        ok &= (maxDeltaErr < 1.0e-4 && maxMix0Err < 1.0e-4);
    }

    // 4. Polarity invert correlation check
    {
        auto build = [] (int len)
        {
            juce::AudioBuffer<double> b (2, len);
            for (int i = 0; i < len; ++i)
            {
                const double s = 0.05 * std::sin (Solis::DSP::kTwoPi * 1000.0 * static_cast<double> (i) / kFs);
                b.setSample (0, i, s);
                b.setSample (1, i, s);
            }
            return b;
        };
        auto pPos = makeDefaultParams();
        pPos.osFactorRtIdx = 0;
        auto pNeg = pPos;
        pNeg.polarityInv = true;

        auto bPos = build (16000);
        auto bNeg = build (16000);
        Solis::DSP::SolisDSPChain cPos, cNeg;
        cPos.prepare (kFs, kMaxBlock, 2, true);
        cNeg.prepare (kFs, kMaxBlock, 2, true);
        processInBlocks (cPos, bPos, pPos, 256);
        processInBlocks (cNeg, bNeg, pNeg, 256);

        double dot = 0.0, ePos = 0.0, eNeg = 0.0;
        for (int i = 10000; i < 15000; ++i)
        {
            const double a = bPos.getSample (0, i);
            const double b = bNeg.getSample (0, i);
            dot  += a * b;
            ePos += a * a;
            eNeg += b * b;
        }
        const double corr = dot / std::sqrt (std::max (ePos * eNeg, 1.0e-24));
        std::printf ("Polarity corr=%.6f\n", corr);
        ok &= (corr < -0.999);
    }

    // 5. AutoGain (DynamicRMS & LockRef) + Safety Soft-Knee Limiter
    {
        Solis::DSP::SolisDSPChain chain;
        chain.prepare (kFs, kMaxBlock, 2, true);
        auto p = makeDefaultParams();
        p.v76Model      = Solis::V76Model::V76_80;
        p.inputTrimDb   = 12.0;
        p.autoGainMode  = Solis::AutoGainMode::DynamicRMS;
        p.osFactorRtIdx = 1;

        juce::AudioBuffer<double> buf (2, 48000);
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const double s = 0.1 * std::sin (Solis::DSP::kTwoPi * 1000.0 * static_cast<double> (i) / kFs);
            buf.setSample (0, i, s);
            buf.setSample (1, i, s);
        }
        const double inRms = rmsBetween (buf, 30000, 10000);
        processInBlocks (chain, buf, p, 256);
        const double outRms = rmsBetween (buf, 30000, 10000);
        const double diffDb = std::abs (Solis::DSP::gainToDb (outRms / std::max (inRms, 1.0e-12)));
        std::printf ("AutoGain DynamicRMS err=%.2f dB  VU_in=%.2f VU_out=%.2f\n",
                     diffDb,
                     chain.getMeterBridge().vuInLeftDb.load(),
                     chain.getMeterBridge().vuOutLeftDb.load());
        ok &= (diffDb < 2.0 && allFinite (buf));

        // LockRef + Safety Limiter extreme drive
        p.autoGainMode  = Solis::AutoGainMode::LockRef;
        p.safetyLimiter = true;
        p.inputTrimDb   = 24.0;
        p.outputLevelDb = 12.0;
        juce::AudioBuffer<double> hot (2, 8192);
        for (int i = 0; i < hot.getNumSamples(); ++i)
        {
            const double s = 10.0 * std::sin (Solis::DSP::kTwoPi * 100.0 * static_cast<double> (i) / kFs);
            hot.setSample (0, i, s);
            hot.setSample (1, i, s);
        }
        processInBlocks (chain, hot, p, 127);
        double maxAbs = 0.0;
        for (int i = 0; i < hot.getNumSamples(); ++i)
            maxAbs = std::max (maxAbs, std::max (std::abs (hot.getSample (0, i)), std::abs (hot.getSample (1, i))));
        std::printf ("SafetyLimiter extreme max|y|=%.5f\n", maxAbs);
        ok &= (allFinite (hot) && maxAbs < 1.0);
    }

    // 6. Float vs Double parity + chunking (> maxBlockSize) + Offline OS switch
    {
        auto p = makeDefaultParams();
        p.v76Model           = Solis::V76Model::V76_120;
        p.inputFixedFilters  = true;
        p.lowCut             = Solis::LowCutOption::Cut1;
        p.highCut            = Solis::HighCutOption::Cut12kHz;
        p.inductorCore       = Solis::InductorCore::NickelIron;
        p.dcBlockerMode      = Solis::DCBlockerMode::Hz10;
        p.osFactorRtIdx      = 1;
        p.osFactorOfflineIdx = 2;

        juce::AudioBuffer<float>  bf (2, 4096);
        juce::AudioBuffer<double> bd (2, 4096);
        for (int i = 0; i < 4096; ++i)
        {
            const double s = 0.25 * std::sin (Solis::DSP::kTwoPi * 500.0 * static_cast<double> (i) / kFs);
            bf.setSample (0, i, static_cast<float> (s));
            bf.setSample (1, i, static_cast<float> (s * 0.7));
            bd.setSample (0, i, s);
            bd.setSample (1, i, s * 0.7);
        }

        Solis::DSP::SolisDSPChain cf, cd;
        cf.prepare (kFs, kMaxBlock, 2, true);
        cd.prepare (kFs, kMaxBlock, 2, true);

        cf.process (bf, p, true); // tests chunking (4096 > 256) + offline OS
        cd.process (bd, p, true);

        double maxDiff = 0.0;
        for (int i = 0; i < 4096; ++i)
            maxDiff = std::max (maxDiff, std::abs (static_cast<double> (bf.getSample (0, i)) - bd.getSample (0, i)));
        std::printf ("Float vs Double maxDiff=%.2e  offlineOS=%dx\n", maxDiff, cf.getActiveOversamplingFactor());
        ok &= (maxDiff < 1.0e-5 && cf.getActiveOversamplingFactor() == 4 && allFinite (bd));
    }

    // 7. Mono stability + extreme fuzz / denormal check
    {
        Solis::DSP::SolisDSPChain mono;
        mono.prepare (kFs, kMaxBlock, 1, true);
        auto p = makeDefaultParams();
        p.v76Model      = Solis::V76Model::V76_80;
        p.osFactorRtIdx = 2;

        juce::AudioBuffer<double> fuzz (1, 4096);
        for (int i = 0; i < fuzz.getNumSamples(); ++i)
        {
            const double v = (i % 97 == 0) ? 50.0 : ((i % 2 == 0) ? 1.0e-30 : -1.0e-30);
            fuzz.setSample (0, i, v);
        }
        processInBlocks (mono, fuzz, p, 13);
        const bool monoOk = allFinite (fuzz);
        std::printf ("Mono fuzz/denormal ok=%s\n", monoOk ? "yes" : "NO");
        ok &= monoOk;
    }

    std::printf ("SolisDSPChainTests: %s\n", ok ? "ALL PASSED" : "FAILED");
    return ok ? 0 : 1;
}
