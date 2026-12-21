#include "DSP/Core/MathUtils.h"
#include "DSP/Filters/V76InputFilters.h"
#include "DSP/Filters/V76PassiveEQ.h"
#include "Parameters/ModelSpecs.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace
{
    template <typename FilterFn>
    double measureSteadyStateDb (FilterFn&& processSample,
                                 double freqHz,
                                 double sampleRate,
                                 double amplitude = 0.05) noexcept
    {
        const double omega = Solis::DSP::kTwoPi * freqHz / sampleRate;
        const int settleSamples  = static_cast<int> (std::max (0.25 * sampleRate, 16.0 * sampleRate / freqHz));
        const int measureSamples = static_cast<int> (std::max (0.10 * sampleRate,  6.0 * sampleRate / freqHz));

        for (int n = 0; n < settleSamples; ++n)
            (void) processSample (amplitude * std::sin (omega * static_cast<double> (n)));

        double sumSq = 0.0;
        for (int n = settleSamples; n < settleSamples + measureSamples; ++n)
        {
            const double y = processSample (amplitude * std::sin (omega * static_cast<double> (n)));
            if (!std::isfinite (y))
                return -999.0;
            sumSq += y * y;
        }

        const double outRms = std::sqrt (sumSq / static_cast<double> (measureSamples));
        const double inRms  = amplitude * Solis::DSP::kInvSqrt2;
        return Solis::DSP::gainToDb (outRms / std::max (inRms, 1.0e-12), -120.0);
    }

    double evalInputFilterDb (Solis::V76Model model, bool enabled, double freqHz, double fs = 48000.0) noexcept
    {
        Solis::DSP::V76InputFilters flt;
        flt.prepare (fs);
        flt.configure (model, enabled);
        return measureSteadyStateDb ([&] (double x) { return flt.processSample (x); }, freqHz, fs);
    }

    double evalPassiveEqDb (Solis::V76Model model,
                            Solis::LowCutOption lc,
                            Solis::HighCutOption hc,
                            Solis::InductorCore core,
                            double freqHz,
                            double fs = 48000.0,
                            double amplitude = 0.05) noexcept
    {
        Solis::DSP::V76PassiveEQ eq;
        eq.prepare (fs);
        eq.configure (model, lc, hc, core);
        return measureSteadyStateDb ([&] (double x) { return eq.processSample (x); }, freqHz, fs, amplitude);
    }
}

int main()
{
    bool ok = true;

    const double in40  = evalInputFilterDb (Solis::V76Model::V76_80, true,  40.0);
    const double in1k  = evalInputFilterDb (Solis::V76Model::V76_80, true,  1000.0);
    const double in15k = evalInputFilterDb (Solis::V76Model::V76_80, true,  15000.0, 192000.0);
    const double m40   = evalInputFilterDb (Solis::V76Model::V76_M,  true,  40.0);
    std::printf ("InputFilters: 40Hz=%.2f dB  1kHz=%.2f dB  15kHz@192k=%.2f dB  V76/M@40Hz=%.2f dB\n",
                 in40, in1k, in15k, m40);
    ok &= (std::abs (in40  + 3.0) < 0.5);
    ok &= (std::abs (in1k)        < 0.1);
    ok &= (std::abs (in15k + 3.0) < 0.5);
    ok &= (std::abs (m40)         < 0.01);

    const double v80_80   = evalPassiveEqDb (Solis::V76Model::V76_80,  Solis::LowCutOption::Cut1,      Solis::HighCutOption::Flat,    Solis::InductorCore::Ferrite,    80.0);
    const double v80_300  = evalPassiveEqDb (Solis::V76Model::V76_80,  Solis::LowCutOption::Cut2,      Solis::HighCutOption::Flat,    Solis::InductorCore::Ferrite,    300.0);
    const double v80_both = evalPassiveEqDb (Solis::V76Model::V76_80,  Solis::LowCutOption::Cut1Plus2, Solis::HighCutOption::Flat,    Solis::InductorCore::Ferrite,    80.0);
    const double v120_120 = evalPassiveEqDb (Solis::V76Model::V76_120, Solis::LowCutOption::Cut1,      Solis::HighCutOption::Flat,    Solis::InductorCore::Ferrite,    120.0);
    const double vs_30    = evalPassiveEqDb (Solis::V76Model::V76_S,   Solis::LowCutOption::Cut1,      Solis::HighCutOption::Flat,    Solis::InductorCore::NickelIron, 30.0);
    const double vs_60    = evalPassiveEqDb (Solis::V76Model::V76_S,   Solis::LowCutOption::Cut2,      Solis::HighCutOption::Flat,    Solis::InductorCore::NickelIron, 60.0);
    const double vs_120   = evalPassiveEqDb (Solis::V76Model::V76_S,   Solis::LowCutOption::Cut1Plus2, Solis::HighCutOption::Flat,    Solis::InductorCore::NickelIron, 120.0);
    const double hi_3k    = evalPassiveEqDb (Solis::V76Model::V76_80,  Solis::LowCutOption::Flat,      Solis::HighCutOption::Cut3kHz, Solis::InductorCore::Ferrite,    3000.0);
    const double hi_12k   = evalPassiveEqDb (Solis::V76Model::V76_S,   Solis::LowCutOption::Flat,      Solis::HighCutOption::Cut12kHz,Solis::InductorCore::NickelIron, 12000.0, 192000.0);
    const double vm_both  = evalPassiveEqDb (Solis::V76Model::V76_M,   Solis::LowCutOption::Cut1Plus2, Solis::HighCutOption::Cut3kHz, Solis::InductorCore::Ferrite,    80.0);

    std::printf ("PassiveEQ: 80=%.2f  300=%.2f  80+300@80=%.2f  120=%.2f  S30=%.2f  S60=%.2f  S120=%.2f  3k=%.2f  12k=%.2f  M=%.2f\n",
                 v80_80, v80_300, v80_both, v120_120, vs_30, vs_60, vs_120, hi_3k, hi_12k, vm_both);

    ok &= (v80_80   < -2.0 && v80_80   > -5.0);
    ok &= (v80_300  < -2.0 && v80_300  > -5.0);
    ok &= (v80_both < -20.0);
    ok &= (v120_120 < -2.0 && v120_120 > -5.0);
    ok &= (vs_30    < -3.0 && vs_30    > -7.0);
    ok &= (vs_60    < -3.0 && vs_60    > -7.0);
    ok &= (vs_120   < -3.0 && vs_120   > -7.0);
    ok &= (hi_3k    < -2.0 && hi_3k    > -5.0);
    ok &= (hi_12k   < -2.5 && hi_12k   > -6.0);
    ok &= (std::abs (vm_both) < 0.01);

    const double niFeLow  = evalPassiveEqDb (Solis::V76Model::V76_80, Solis::LowCutOption::Cut1, Solis::HighCutOption::Flat, Solis::InductorCore::NickelIron, 80.0, 48000.0, 0.01);
    const double niFeHigh = evalPassiveEqDb (Solis::V76Model::V76_80, Solis::LowCutOption::Cut1, Solis::HighCutOption::Flat, Solis::InductorCore::NickelIron, 80.0, 48000.0, 4.0);
    std::printf ("Ni-Fe drive@80Hz: low=%.2f dB  high=%.2f dB\n", niFeLow, niFeHigh);
    ok &= (std::isfinite (niFeHigh) && niFeHigh < niFeLow);

    std::printf ("PassiveFilterTests: %s\n", ok ? "ALL PASSED" : "FAILED");
    return ok ? 0 : 1;
}
