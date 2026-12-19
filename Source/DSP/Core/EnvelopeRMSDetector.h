#pragma once

#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace Solis::DSP
{
    class EnvelopeRMSDetector
    {
    public:
        void prepare (double attackMs, double releaseMs, double rmsWindowMs, double sampleRate) noexcept
        {
            const double fs = std::max (sampleRate, 1.0);
            attCoef = std::exp (std::log (0.01) / (std::max (attackMs, 0.1)    * fs * 0.001));
            relCoef = std::exp (std::log (0.01) / (std::max (releaseMs, 0.1)   * fs * 0.001));
            rmsCoef = 1.0 - std::exp (-1.0      / (std::max (rmsWindowMs, 0.1) * fs * 0.001));
            reset();
        }

        void reset() noexcept
        {
            meanSquare = 0.0;
            envelope   = 0.0;
        }

        inline double process (double input) noexcept
        {
            const double sq = input * input;
            meanSquare = sanitizeSample (meanSquare + rmsCoef * (sq - meanSquare));
            const double rms  = std::sqrt (std::max (0.0, meanSquare));
            const double coef = (rms > envelope) ? attCoef : relCoef;
            envelope = sanitizeSample (coef * (envelope - rms) + rms);
            return envelope;
        }

        double getEnvelope() const noexcept { return envelope; }

    private:
        double attCoef    = 0.0;
        double relCoef    = 0.0;
        double rmsCoef    = 0.0;
        double meanSquare = 0.0;
        double envelope   = 0.0;
    };
}
