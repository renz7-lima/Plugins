#pragma once

#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace Solis::DSP
{
    class VUBallistics
    {
    public:
        void prepare (double sampleRate) noexcept
        {
            const double fs = std::max (sampleRate, 100.0);
            constexpr double f0   = 2.47;
            constexpr double zeta = 0.81;

            const double w0    = kTwoPi * f0 / fs;
            const double cosw  = std::cos (w0);
            const double sinw  = std::sin (w0);
            const double alpha = sinw * zeta; // equivalente a sin(w0) / (2 * Q) con Q = 1 / (2 * zeta)
            const double invA0 = 1.0 / (1.0 + alpha);

            b0 = (0.5 * (1.0 - cosw)) * invA0;
            b1 = (1.0 - cosw) * invA0;
            b2 = b0;
            a1 = (-2.0 * cosw) * invA0;
            a2 = (1.0 - alpha) * invA0;

            reset();
        }

        void reset() noexcept
        {
            z1 = 0.0;
            z2 = 0.0;
            levelRms = 0.0;
        }

        inline double process (double sample) noexcept
        {
            const double rectified = std::abs (sanitizeSample (sample)) * kRectToRms;
            const double y = b0 * rectified + z1;
            z1 = sanitizeSample (b1 * rectified - a1 * y + z2);
            z2 = sanitizeSample (b2 * rectified - a2 * y);
            levelRms = std::max (0.0, y);
            return levelRms;
        }

        // Un tono senoidal con amplitud pico en vuRefDbfs lee exactamente 0.0 VU
        double getVuDb (double vuRefDbfs = -18.0) const noexcept
        {
            const double refRms = dbToGain (vuRefDbfs) * kInvSqrt2;
            return gainToDb (levelRms / std::max (refRms, 1.0e-12), -60.0);
        }

        double getRms() const noexcept { return levelRms; }

    private:
        double b0 = 0.0, b1 = 0.0, b2 = 0.0;
        double a1 = 0.0, a2 = 0.0;
        double z1 = 0.0, z2 = 0.0;
        double levelRms = 0.0;
    };
}
