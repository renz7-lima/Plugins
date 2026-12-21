#include "DSP/Filters/V76InputFilters.h"

#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Solis::DSP
{
    void V76InputFilters::TptSvf::setCutoff (double cutoffHz, double q, double fs) noexcept
    {
        const double fc = std::clamp (cutoffHz, 1.0, 0.45 * std::max (fs, 100.0));
        g  = std::tan (std::numbers::pi * fc / std::max (fs, 100.0));
        k  = 1.0 / std::max (q, 0.1);
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    void V76InputFilters::TptSvf::reset() noexcept
    {
        ic1 = 0.0;
        ic2 = 0.0;
    }

    double V76InputFilters::TptSvf::processHP (double x) noexcept
    {
        const double v3 = x - ic2;
        const double v1 = a1 * ic1 + a2 * v3;
        const double v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = sanitizeSample (2.0 * v1 - ic1);
        ic2 = sanitizeSample (2.0 * v2 - ic2);
        return sanitizeSample (x - k * v1 - v2);
    }

    double V76InputFilters::TptSvf::processLP (double x) noexcept
    {
        const double v3 = x - ic2;
        const double v1 = a1 * ic1 + a2 * v3;
        const double v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = sanitizeSample (2.0 * v1 - ic1);
        ic2 = sanitizeSample (2.0 * v2 - ic2);
        return sanitizeSample (v2);
    }

    void V76InputFilters::prepare (double newSampleRate) noexcept
    {
        sampleRate = std::max (newSampleRate, 100.0);
        updateCoefficients();
        reset();
    }

    void V76InputFilters::reset() noexcept
    {
        hpf40.reset();
        lpf15k.reset();
    }

    void V76InputFilters::configure (V76Model model, bool enabled) noexcept
    {
        const bool nextActive = enabled && (model != V76Model::V76_M);
        if (model == currentModel && enabled == userEnabled && nextActive == active)
            return;

        const bool wasActive = active;
        currentModel = model;
        userEnabled  = enabled;
        active       = nextActive;

        if (!wasActive && active)
            reset();
    }

    void V76InputFilters::updateCoefficients() noexcept
    {
        constexpr double kButterworthQ = 0.7071067811865475;
        hpf40.setCutoff  (40.0,    kButterworthQ, sampleRate);
        lpf15k.setCutoff (15000.0, kButterworthQ, sampleRate);
    }

    double V76InputFilters::processSample (double input) noexcept
    {
        const double x = sanitizeSample (input);
        if (!active)
            return x;

        return lpf15k.processLP (hpf40.processHP (x));
    }
}
