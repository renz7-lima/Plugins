#pragma once

#include "DSP/Core/MathUtils.h"

#include <algorithm>

namespace Solis::DSP
{
    class DCBlocker
    {
    public:
        void prepare (double newSampleRate, double cutoffHz = 10.0) noexcept
        {
            sampleRate = std::max (newSampleRate, 1.0);
            setCutoff (cutoffHz);
            reset();
        }

        void setCutoff (double cutoffHz) noexcept
        {
            if (cutoffHz <= 0.0)
            {
                enabled = false;
                return;
            }

            enabled = true;
            r = std::clamp (1.0 - (kTwoPi * cutoffHz / sampleRate), 0.5, 0.999999);
        }

        void reset() noexcept
        {
            x1 = 0.0;
            y1 = 0.0;
        }

        inline double process (double x) noexcept
        {
            if (!enabled)
                return x;

            const double y = sanitizeSample (x - x1 + (r * y1));
            x1 = x;
            y1 = y;
            return y;
        }

    private:
        double sampleRate = 48000.0;
        double r          = 0.9987;
        double x1         = 0.0;
        double y1         = 0.0;
        bool   enabled    = true;
    };
}
