#pragma once

#include "DSP/Core/DCBlocker.h"
#include "DSP/Core/EnvelopeRMSDetector.h"
#include "DSP/Core/LatencyCompensator.h"
#include "DSP/Core/ParamSmoother.h"
#include "DSP/Metering/MeterBridge.h"
#include "DSP/Metering/TruePeakMeter.h"
#include "DSP/Metering/VUBallistics.h"
#include "Parameters/ModelSpecs.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <memory>

namespace Solis::DSP
{
    struct ProcessParams
    {
        bool          bypass        = false;
        bool          deltaListen   = false;
        InputMode     inputMode     = InputMode::Mic;
        InputPad      inputPad      = InputPad::Off;
        double        inputTrimDb   = 0.0;
        bool          polarityInv   = false;
        double        vuRefDbfs     = -18.0;
        ChannelMode   channelMode   = ChannelMode::StereoLinked;
        double        mixPercent    = 100.0;
        DCBlockerMode dcBlockerMode = DCBlockerMode::Hz10;
        double        outputLevelDb = 0.0;
        AutoGainMode  autoGainMode  = AutoGainMode::Static;
        bool          safetyLimiter = false;

        // Settings no automables (factorIdx: 0=1x, 1=2x, 2=4x, 3=8x, 4=16x)
        int           osFactorRtIdx      = 2; // 4x default en tiempo real
        int           osFactorOfflineIdx = 3; // 8x default en offline render
        int           osFilterTypeIdx    = 0; // 0=FIR linear phase, 1=Polyphase IIR
        bool          osMaxQuality       = true;
    };

    class SolisDSPChain
    {
    public:
        SolisDSPChain() = default;

        void prepare (double sampleRate, int maxBlockSize, int numChannels, bool maxQuality);
        void reset() noexcept;

        // Procesa en sub-bloques <= preparedMaxBlockSize; nunca asigna memoria
        template <typename SampleType>
        void process (juce::AudioBuffer<SampleType>& buffer,
                      const ProcessParams& params,
                      bool isNonRealtime) noexcept;

        int getLatencyInSamples() const noexcept { return currentLatencySamples; }
        int getActiveOversamplingFactor() const noexcept { return activeOsFactor; }
        bool getPreparedMaxQuality() const noexcept { return preparedMaxQuality; }

        MeterBridge& getMeterBridge() noexcept { return meterBridge; }
        const MeterBridge& getMeterBridge() const noexcept { return meterBridge; }

    private:
        static constexpr int kMaxChannels = 2;
        static constexpr int kNumFilterTypes = 2; // 0=FIR, 1=IIR
        static constexpr int kNumOsStages    = 4; // 2x, 4x, 8x, 16x

        void selectOversampler (int factorIdx, int filterTypeIdx) noexcept;
        static double getDcCutoffHz (DCBlockerMode mode) noexcept;
        static double applySafetySoftKnee (double x) noexcept;
        void processChunkDouble (int numChannels, int numSamples, const ProcessParams& params, bool isNonRealtime) noexcept;

        double hostSampleRate       = 48000.0;
        int    preparedMaxBlockSize = 512;
        int    preparedNumChannels  = 2;
        bool   preparedMaxQuality   = true;

        int activeOsFilterTypeIdx   = 0;
        int activeOsFactorIdx       = 0;
        int activeOsFactor          = 1;
        int currentLatencySamples   = 0;
        double currentDcCutoffHz    = 10.0;

        bool   lockRefCaptured      = false;
        double lockRefGain          = 1.0;

        // [filterType][stageIdx: 0->2x, 1->4x, 2->8x, 3->16x]
        std::array<std::array<std::unique_ptr<juce::dsp::Oversampling<double>>, kNumOsStages>, kNumFilterTypes> oversamplers;

        juce::AudioBuffer<double> dryBuffer;
        juce::AudioBuffer<double> wetBuffer;

        LatencyCompensator latencyCompensator;
        std::array<DCBlocker, kMaxChannels>           dcBlockers;
        std::array<VUBallistics, kMaxChannels>        vuIn;
        std::array<VUBallistics, kMaxChannels>        vuOut;
        std::array<TruePeakMeter, kMaxChannels>       peakIn;
        std::array<TruePeakMeter, kMaxChannels>       peakOut;
        std::array<EnvelopeRMSDetector, kMaxChannels> rmsIn;
        std::array<EnvelopeRMSDetector, kMaxChannels> rmsWet;

        ParamSmoother<double> bypassSmoother;
        ParamSmoother<double> deltaSmoother;
        ParamSmoother<double> polaritySmoother;
        ParamSmoother<double> inputGainSmoother;
        ParamSmoother<double> outputGainSmoother;
        ParamSmoother<double> autoGainSmoother;
        ParamSmoother<double> mixSmoother;

        MeterBridge meterBridge;
    };
}
