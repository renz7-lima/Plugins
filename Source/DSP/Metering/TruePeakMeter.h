#pragma once

#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace Solis::DSP
{
    class TruePeakMeter
    {
    public:
        void prepare (double sampleRate, double releaseMs = 400.0) noexcept
        {
            const double fs = std::max (sampleRate, 1.0);
            releaseCoeff = std::exp (-1.0 / (std::max (releaseMs, 10.0) * 0.001 * fs));
            reset();
        }

        void reset() noexcept
        {
            p0 = p1 = p2 = 0.0;
            peak = 0.0;
        }

        inline double process (double sample) noexcept
        {
            const double p3 = sanitizeSample (sample);

            // Polinomio cúbico Catmull-Rom entre p1 (t=0) y p2 (t=1)
            const double c0 = p1;
            const double c1 = 0.5 * (p2 - p0);
            const double c2 = p0 - 2.5 * p1 + 2.0 * p2 - 0.5 * p3;
            const double c3 = 0.5 * (p3 - p0) + 1.5 * (p1 - p2);

            double localMax = std::max (std::abs (p1), std::abs (p3));
            for (const double t : { 0.25, 0.5, 0.75 })
            {
                const double interp = ((c3 * t + c2) * t + c1) * t + c0;
                localMax = std::max (localMax, std::abs (interp));
            }

            p0 = p1;
            p1 = p2;
            p2 = p3;

            peak = std::max (localMax, peak * releaseCoeff);
            return peak;
        }

        double getPeakLinear() const noexcept { return peak; }
        double getPeakDb()     const noexcept { return gainToDb (peak, -120.0); }

    private:
        double releaseCoeff = 0.9999;
        double p0 = 0.0, p1 = 0.0, p2 = 0.0;
        double peak = 0.0;
    };
}
