#include "DSP/Engine/SolisDSPChain.h"

#include "DSP/Core/MathUtils.h"
#include "DSP/Engine/StereoMatrix.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace Solis::DSP
{
    double SolisDSPChain::getDcCutoffHz (DCBlockerMode mode) noexcept
    {
        switch (mode)
        {
            case DCBlockerMode::Off:  return 0.0;
            case DCBlockerMode::Hz5:  return 5.0;
            case DCBlockerMode::Hz10: return 10.0;
            case DCBlockerMode::Hz20: return 20.0;
        }
        return 10.0;
    }

    double SolisDSPChain::applySafetySoftKnee (double x) noexcept
    {
        constexpr double kKnee = 0.85;
        constexpr double kHead = 1.0 - kKnee;
        const double ax = std::abs (x);
        if (ax <= kKnee)
            return x;

        const double compressed = kKnee + kHead * std::tanh ((ax - kKnee) / kHead);
        return (x >= 0.0) ? compressed : -compressed;
    }

    void SolisDSPChain::prepare (double sampleRate, int maxBlockSize, int numChannels, bool maxQuality)
    {
        hostSampleRate       = std::max (sampleRate, 100.0);
        preparedMaxBlockSize = std::max (maxBlockSize, 1);
        preparedNumChannels  = std::clamp (numChannels, 1, kMaxChannels);
        preparedMaxQuality   = maxQuality;

        dryBuffer.setSize (preparedNumChannels, preparedMaxBlockSize, false, true, false);
        wetBuffer.setSize (preparedNumChannels, preparedMaxBlockSize, false, true, false);

        int maxLatencyFound = 256;
        for (int fType = 0; fType < kNumFilterTypes; ++fType)
        {
            const auto juceFilterType = (fType == 0)
                ? juce::dsp::Oversampling<double>::FilterType::filterHalfBandFIREquiripple
                : juce::dsp::Oversampling<double>::FilterType::filterHalfBandPolyphaseIIR;

            for (int stage = 0; stage < kNumOsStages; ++stage)
            {
                const auto factorExp = static_cast<std::size_t> (stage + 1);
                auto os = std::make_unique<juce::dsp::Oversampling<double>> (
                    static_cast<std::size_t> (preparedNumChannels),
                    factorExp,
                    juceFilterType,
                    preparedMaxQuality,
                    /*useIntegerLatency=*/true);

                os->initProcessing (static_cast<std::size_t> (preparedMaxBlockSize));
                const int lat = static_cast<int> (std::llround (os->getLatencyInSamples()));
                maxLatencyFound = std::max (maxLatencyFound, lat + 16);
                oversamplers[static_cast<std::size_t> (fType)][static_cast<std::size_t> (stage)] = std::move (os);
            }
        }

        latencyCompensator.prepare (static_cast<std::size_t> (preparedNumChannels),
                                    static_cast<std::size_t> (maxLatencyFound));

        for (int ch = 0; ch < kMaxChannels; ++ch)
        {
            const auto idx = static_cast<std::size_t> (ch);
            bv511[idx].prepare (hostSampleRate);
            bv512[idx].prepare (hostSampleRate);
            tubeAmp[idx].prepare (hostSampleRate);
            inputFilters[idx].prepare (hostSampleRate);
            passiveEq[idx].prepare (hostSampleRate);
            dcBlockers[idx].prepare (hostSampleRate, currentDcCutoffHz);
            vuIn[idx].prepare (hostSampleRate);
            vuOut[idx].prepare (hostSampleRate);
            peakIn[idx].prepare (hostSampleRate, 400.0);
            peakOut[idx].prepare (hostSampleRate, 400.0);
            rmsIn[idx].prepare (50.0, 250.0, 100.0, hostSampleRate);
            rmsWet[idx].prepare (50.0, 250.0, 100.0, hostSampleRate);
        }

        bypassSmoother.prepare     (8.0,  hostSampleRate);
        deltaSmoother.prepare      (8.0,  hostSampleRate);
        polaritySmoother.prepare   (5.0,  hostSampleRate);
        inputGainSmoother.prepare  (15.0, hostSampleRate);
        outputGainSmoother.prepare (15.0, hostSampleRate);
        autoGainSmoother.prepare   (40.0, hostSampleRate);
        mixSmoother.prepare        (15.0, hostSampleRate);

        bypassSmoother.setCurrentAndTargetValue     (0.0);
        deltaSmoother.setCurrentAndTargetValue      (0.0);
        polaritySmoother.setCurrentAndTargetValue   (1.0);
        inputGainSmoother.setCurrentAndTargetValue  (1.0);
        outputGainSmoother.setCurrentAndTargetValue (1.0);
        autoGainSmoother.setCurrentAndTargetValue   (1.0);
        mixSmoother.setCurrentAndTargetValue        (1.0);

        activeOsFactorIdx     = 0;
        activeOsFilterTypeIdx = 0;
        activeOsFactor        = 1;
        currentLatencySamples = 0;
        selectOversampler (2, 0);

        reset();
    }

    void SolisDSPChain::reset() noexcept
    {
        for (auto& filterRow : oversamplers)
            for (auto& os : filterRow)
                if (os != nullptr)
                    os->reset();

        latencyCompensator.reset();

        for (int ch = 0; ch < kMaxChannels; ++ch)
        {
            const auto idx = static_cast<std::size_t> (ch);
            bv511[idx].reset();
            bv512[idx].reset();
            tubeAmp[idx].reset();
            inputFilters[idx].reset();
            passiveEq[idx].reset();
            dcBlockers[idx].reset();
            vuIn[idx].reset();
            vuOut[idx].reset();
            peakIn[idx].reset();
            peakOut[idx].reset();
            rmsIn[idx].reset();
            rmsWet[idx].reset();
        }

        lockRefCaptured = false;
        lockRefGain     = 1.0;
        meterBridge.reset();
    }

    void SolisDSPChain::selectOversampler (int factorIdx, int filterTypeIdx) noexcept
    {
        const int clampedFactor = std::clamp (factorIdx, 0, kNumOsStages);
        const int clampedFilter = std::clamp (filterTypeIdx, 0, kNumFilterTypes - 1);

        if (clampedFactor == activeOsFactorIdx && clampedFilter == activeOsFilterTypeIdx)
            return;

        activeOsFactorIdx     = clampedFactor;
        activeOsFilterTypeIdx = clampedFilter;

        if (activeOsFactorIdx == 0)
        {
            activeOsFactor        = 1;
            currentLatencySamples = 0;
        }
        else
        {
            auto* os = oversamplers[static_cast<std::size_t> (activeOsFilterTypeIdx)]
                                   [static_cast<std::size_t> (activeOsFactorIdx - 1)].get();
            if (os != nullptr)
            {
                os->reset();
                activeOsFactor        = static_cast<int> (os->getOversamplingFactor());
                currentLatencySamples = static_cast<int> (std::llround (os->getLatencyInSamples()));
            }
        }

        latencyCompensator.setDelaySamples (static_cast<std::size_t> (std::max (0, currentLatencySamples)));

        const double osSampleRate = hostSampleRate * static_cast<double> (activeOsFactor);
        for (int ch = 0; ch < kMaxChannels; ++ch)
        {
            const auto idx = static_cast<std::size_t> (ch);
            bv511[idx].prepare (osSampleRate);
            bv512[idx].prepare (osSampleRate);
            tubeAmp[idx].prepare (osSampleRate);
            inputFilters[idx].prepare (osSampleRate);
            passiveEq[idx].prepare (osSampleRate);
            dcBlockers[idx].prepare (osSampleRate, currentDcCutoffHz);
        }

        meterBridge.latencySamples.store (currentLatencySamples, std::memory_order_relaxed);
        meterBridge.activeOsFactor.store (activeOsFactor, std::memory_order_relaxed);
    }

    void SolisDSPChain::processChunkDouble (int numChannels,
                                            int numSamples,
                                            const ProcessParams& params,
                                            bool isNonRealtime) noexcept
    {
        const int requestedOsIdx = isNonRealtime ? params.osFactorOfflineIdx : params.osFactorRtIdx;
        selectOversampler (requestedOsIdx, params.osFilterTypeIdx);

        const double requestedDcHz = getDcCutoffHz (params.dcBlockerMode);
        if (std::abs (requestedDcHz - currentDcCutoffHz) > 0.01)
        {
            currentDcCutoffHz = requestedDcHz;
            for (auto& dc : dcBlockers)
                dc.setCutoff (currentDcCutoffHz);
        }

        const bool isMicMode = (params.inputMode == InputMode::Mic);
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const auto idx = static_cast<std::size_t> (ch);
            bv511[idx].configure (params.v76Model, isMicMode);
            bv512[idx].configure (params.v76Model);
            tubeAmp[idx].configure (params.v76Model);
            inputFilters[idx].configure (params.v76Model, params.inputFixedFilters);
            passiveEq[idx].configure (params.v76Model, params.lowCut, params.highCut, params.inductorCore);
        }

        const double padDb = (params.inputPad == InputPad::Pad20dB) ? -20.0
                           : (params.inputPad == InputPad::Pad28dB) ? -28.0
                           : 0.0;
        const double targetInputGain  = dbToGain (params.inputTrimDb + padDb);
        const double targetPolarity   = params.polarityInv ? -1.0 : 1.0;
        const double targetOutputGain = (params.outputLevelDb <= kOutputMuteFloorDb + 0.05)
                                          ? 0.0
                                          : dbToGain (params.outputLevelDb);
        const double targetMix        = std::clamp (params.mixPercent * 0.01, 0.0, 1.0);
        const double targetDelta      = params.deltaListen ? 1.0 : 0.0;
        const double targetBypass     = params.bypass ? 1.0 : 0.0;

        if (params.autoGainMode != AutoGainMode::LockRef)
            lockRefCaptured = false;

        double* dryL = dryBuffer.getWritePointer (0);
        double* dryR = (numChannels > 1) ? dryBuffer.getWritePointer (1) : nullptr;
        double* wetL = wetBuffer.getWritePointer (0);
        double* wetR = (numChannels > 1) ? wetBuffer.getWritePointer (1) : nullptr;

        double blockRmsInSum = 0.0;
        for (int i = 0; i < numSamples; ++i)
        {
            const double inL = sanitizeSample (wetL[i]);
            const double inR = (wetR != nullptr) ? sanitizeSample (wetR[i]) : inL;

            vuIn[0].process (inL);
            peakIn[0].process (inL);
            rmsIn[0].process (inL);

            if (wetR != nullptr)
            {
                vuIn[1].process (inR);
                peakIn[1].process (inR);
                rmsIn[1].process (inR);
                blockRmsInSum += 0.5 * (rmsIn[0].getEnvelope() + rmsIn[1].getEnvelope());
            }
            else
            {
                blockRmsInSum += rmsIn[0].getEnvelope();
            }

            double d0 = latencyCompensator.processSample (0, inL);
            double d1 = (dryR != nullptr) ? latencyCompensator.processSample (1, inR) : d0;
            latencyCompensator.advance();

            const double inGain   = inputGainSmoother.process (targetInputGain);
            const double polarity = polaritySmoother.process (targetPolarity);

            double w0 = inL * inGain * polarity;
            double w1 = inR * inGain * polarity;

            if (numChannels > 1)
            {
                StereoMatrix::encode (params.channelMode, d0, d1);
                StereoMatrix::encode (params.channelMode, w0, w1);
                dryR[i] = d1;
                wetR[i] = w1;
            }

            dryL[i] = d0;
            wetL[i] = w0;
        }

        juce::dsp::AudioBlock<double> wetBlock (wetBuffer.getArrayOfWritePointers(),
                                                static_cast<std::size_t> (numChannels),
                                                static_cast<std::size_t> (numSamples));

        const bool eqInterStage = (params.filterLocation == FilterLocation::AuthenticInterStage);

        auto runCore = [this, eqInterStage] (juce::dsp::AudioBlock<double>& block) noexcept
        {
            const auto chCount  = block.getNumChannels();
            const auto nSamples = block.getNumSamples();
            for (std::size_t ch = 0; ch < chCount; ++ch)
            {
                auto* ptr   = block.getChannelPointer (ch);
                auto& xfIn  = bv511[ch];
                auto& xfOut = bv512[ch];
                auto& amp   = tubeAmp[ch];
                auto& inFlt = inputFilters[ch];
                auto& eq    = passiveEq[ch];
                auto& dc    = dcBlockers[ch];

                for (std::size_t i = 0; i < nSamples; ++i)
                {
                    double s = xfIn.processSample (ptr[i]);
                    s = inFlt.processSample (s);

                    if (eqInterStage)
                        s = amp.processSample (s, [&eq] (double inter) noexcept { return eq.processSample (inter); });
                    else
                        s = amp.processSample (s);

                    s = xfOut.processSample (s);

                    if (!eqInterStage)
                        s = eq.processSample (s);

                    ptr[i] = dc.process (s);
                }
            }
        };

        if (activeOsFactorIdx == 0)
        {
            runCore (wetBlock);
        }
        else
        {
            auto* os = oversamplers[static_cast<std::size_t> (activeOsFilterTypeIdx)]
                                   [static_cast<std::size_t> (activeOsFactorIdx - 1)].get();
            if (os != nullptr)
            {
                const juce::dsp::AudioBlock<const double> wetConstBlock (wetBlock);
                auto oversampledBlock = os->processSamplesUp (wetConstBlock);
                runCore (oversampledBlock);
                os->processSamplesDown (wetBlock);
            }
        }

        double blockRmsWetSum = 0.0;
        for (int i = 0; i < numSamples; ++i)
        {
            rmsWet[0].process (wetL[i]);
            if (wetR != nullptr)
            {
                rmsWet[1].process (wetR[i]);
                blockRmsWetSum += 0.5 * (rmsWet[0].getEnvelope() + rmsWet[1].getEnvelope());
            }
            else
            {
                blockRmsWetSum += rmsWet[0].getEnvelope();
            }
        }

        const double avgRmsIn  = blockRmsInSum  / static_cast<double> (numSamples);
        const double avgRmsWet = blockRmsWetSum / static_cast<double> (numSamples);

        double targetAutoGain = 1.0;
        constexpr double kMinRmsFloor = 1.0e-3;
        if (params.autoGainMode == AutoGainMode::DynamicRMS)
        {
            if (avgRmsIn > kMinRmsFloor && avgRmsWet > kMinRmsFloor)
                targetAutoGain = std::clamp (avgRmsIn / avgRmsWet, dbToGain (-24.0), dbToGain (24.0));
        }
        else if (params.autoGainMode == AutoGainMode::LockRef)
        {
            if (!lockRefCaptured && avgRmsIn > kMinRmsFloor && avgRmsWet > kMinRmsFloor)
            {
                lockRefGain     = std::clamp (avgRmsIn / avgRmsWet, dbToGain (-24.0), dbToGain (24.0));
                lockRefCaptured = true;
            }
            targetAutoGain = lockRefGain;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            const double autoG  = autoGainSmoother.process (targetAutoGain);
            const double outG   = outputGainSmoother.process (targetOutputGain);
            const double mix    = mixSmoother.process (targetMix);
            const double delta  = deltaSmoother.process (targetDelta);
            const double bypass = bypassSmoother.process (targetBypass);

            double d0 = dryL[i];
            double d1 = (dryR != nullptr) ? dryR[i] : d0;

            double w0 = wetL[i] * autoG * outG;
            double w1 = ((wetR != nullptr) ? wetR[i] : wetL[i]) * autoG * outG;

            const double normal0 = (1.0 - mix) * d0 + mix * w0;
            const double normal1 = (1.0 - mix) * d1 + mix * w1;

            double out0 = (1.0 - delta) * normal0 + delta * (w0 - d0);
            double out1 = (1.0 - delta) * normal1 + delta * (w1 - d1);

            out0 = (1.0 - bypass) * out0 + bypass * d0;
            out1 = (1.0 - bypass) * out1 + bypass * d1;

            if (numChannels > 1)
                StereoMatrix::decode (params.channelMode, out0, out1);

            if (params.safetyLimiter)
            {
                out0 = applySafetySoftKnee (out0);
                out1 = applySafetySoftKnee (out1);
            }

            out0 = sanitizeSample (out0);
            out1 = sanitizeSample (out1);

            wetL[i] = out0;
            vuOut[0].process (out0);
            peakOut[0].process (out0);

            if (wetR != nullptr)
            {
                wetR[i] = out1;
                vuOut[1].process (out1);
                peakOut[1].process (out1);
            }
        }

        const double peakInMax  = (numChannels > 1) ? std::max (peakIn[0].getPeakLinear(),  peakIn[1].getPeakLinear())
                                                    : peakIn[0].getPeakLinear();
        const double peakOutMax = (numChannels > 1) ? std::max (peakOut[0].getPeakLinear(), peakOut[1].getPeakLinear())
                                                    : peakOut[0].getPeakLinear();

        meterBridge.vuInLeftDb.store  (static_cast<float> (vuIn[0].getVuDb (params.vuRefDbfs)),  std::memory_order_relaxed);
        meterBridge.vuOutLeftDb.store (static_cast<float> (vuOut[0].getVuDb (params.vuRefDbfs)), std::memory_order_relaxed);

        if (numChannels > 1)
        {
            meterBridge.vuInRightDb.store  (static_cast<float> (vuIn[1].getVuDb (params.vuRefDbfs)),  std::memory_order_relaxed);
            meterBridge.vuOutRightDb.store (static_cast<float> (vuOut[1].getVuDb (params.vuRefDbfs)), std::memory_order_relaxed);
        }
        else
        {
            meterBridge.vuInRightDb.store  (static_cast<float> (vuIn[0].getVuDb (params.vuRefDbfs)),  std::memory_order_relaxed);
            meterBridge.vuOutRightDb.store (static_cast<float> (vuOut[0].getVuDb (params.vuRefDbfs)), std::memory_order_relaxed);
        }

        meterBridge.peakInDb.store  (static_cast<float> (gainToDb (peakInMax,  -120.0)), std::memory_order_relaxed);
        meterBridge.peakOutDb.store (static_cast<float> (gainToDb (peakOutMax, -120.0)), std::memory_order_relaxed);
    }

    template <typename SampleType>
    void SolisDSPChain::process (juce::AudioBuffer<SampleType>& buffer,
                                 const ProcessParams& params,
                                 bool isNonRealtime) noexcept
    {
        const int numSamples  = buffer.getNumSamples();
        const int numChannels = std::min (buffer.getNumChannels(), preparedNumChannels);
        if (numSamples <= 0 || numChannels <= 0)
            return;

        int offset = 0;
        while (offset < numSamples)
        {
            const int chunkSize = std::min (numSamples - offset, preparedMaxBlockSize);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const SampleType* src = buffer.getReadPointer (ch, offset);
                double* dst           = wetBuffer.getWritePointer (ch);
                for (int i = 0; i < chunkSize; ++i)
                    dst[i] = static_cast<double> (src[i]);
            }

            processChunkDouble (numChannels, chunkSize, params, isNonRealtime);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const double* src = wetBuffer.getReadPointer (ch);
                SampleType* dst   = buffer.getWritePointer (ch, offset);
                for (int i = 0; i < chunkSize; ++i)
                    dst[i] = static_cast<SampleType> (src[i]);
            }

            offset += chunkSize;
        }
    }

    template void SolisDSPChain::process<float>  (juce::AudioBuffer<float>&,  const ProcessParams&, bool) noexcept;
    template void SolisDSPChain::process<double> (juce::AudioBuffer<double>&, const ProcessParams&, bool) noexcept;
}
