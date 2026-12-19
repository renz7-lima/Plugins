#pragma once

#include "DSP/Core/MathUtils.h"

#include <cmath>

namespace Solis::DSP
{
    template <typename SampleType = double>
    class ParamSmoother
    {
    public:
        void prepare (double smoothingTimeMs, double sampleRate) noexcept
        {
            if (smoothingTimeMs <= 0.0 || sampleRate <= 0.0)
            {
                a = static_cast<SampleType> (0.0);
                b = static_cast<SampleType> (1.0);
                return;
            }

            const double coeff = std::exp (-kTwoPi / (smoothingTimeMs * 0.001 * sampleRate));
            a = static_cast<SampleType> (coeff);
            b = static_cast<SampleType> (1.0 - coeff);
        }

        void setTargetValue (SampleType newTarget) noexcept
        {
            target = newTarget;
        }

        void setCurrentAndTargetValue (SampleType value) noexcept
        {
            z = value;
            target = value;
        }

        inline SampleType process (SampleType targetValue) noexcept
        {
            target = targetValue;
            z = (target * b) + (z * a);
            return z;
        }

        inline SampleType processNext() noexcept
        {
            z = (target * b) + (z * a);
            return z;
        }

        SampleType getCurrentValue() const noexcept { return z; }
        SampleType getTargetValue()  const noexcept { return target; }

        bool isSmoothing() const noexcept
        {
            return std::abs (target - z) > static_cast<SampleType> (1.0e-7);
        }

    private:
        SampleType a      = static_cast<SampleType> (0.0);
        SampleType b      = static_cast<SampleType> (1.0);
        SampleType z      = static_cast<SampleType> (0.0);
        SampleType target = static_cast<SampleType> (0.0);
    };
}
