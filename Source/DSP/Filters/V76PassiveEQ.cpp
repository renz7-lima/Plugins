#include "DSP/Filters/V76PassiveEQ.h"

#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Solis::DSP
{
    void V76PassiveEQ::InductorSvf::setCutoff (double cutoffHz,
                                               double q,
                                               double fs,
                                               InductorCore core,
                                               double fluxRef) noexcept
    {
        const double safeFs = std::max (fs, 100.0);
        const double fc = std::clamp (cutoffHz, 1.0, 0.45 * safeFs);
        g0 = std::tan (std::numbers::pi * fc / safeFs);
        k  = 1.0 / std::max (q, 0.1);
        a1 = 1.0 / (1.0 + g0 * (g0 + k));
        a2 = g0 * a1;
        a3 = g0 * a2;

        niFeAmount = (core == InductorCore::NickelIron) ? 0.12 : 0.0;
        fluxScale  = std::max (fluxRef, 1.0e-3);
    }

    void V76PassiveEQ::InductorSvf::reset() noexcept
    {
        ic1 = 0.0;
        ic2 = 0.0;
    }

    double V76PassiveEQ::InductorSvf::processHP (double x) noexcept
    {
        if (!enabled)
            return x;

        double c1 = a1;
        double c2 = a2;
        double c3 = a3;

        if (niFeAmount > 0.0)
        {
            const double u    = ic1 / fluxScale;
            const double u2   = u * u;
            const double gEff = std::min (g0 * (1.0 + niFeAmount * (u2 / (1.0 + u2))), 6.31375);
            c1 = 1.0 / (1.0 + gEff * (gEff + k));
            c2 = gEff * c1;
            c3 = gEff * c2;
        }

        const double v3 = x - ic2;
        const double v1 = c1 * ic1 + c2 * v3;
        const double v2 = ic2 + c2 * ic1 + c3 * v3;
        ic1 = sanitizeSample (2.0 * v1 - ic1);
        ic2 = sanitizeSample (2.0 * v2 - ic2);
        return sanitizeSample (x - k * v1 - v2);
    }

    double V76PassiveEQ::InductorSvf::processLP (double x) noexcept
    {
        if (!enabled)
            return x;

        double c1 = a1;
        double c2 = a2;
        double c3 = a3;

        if (niFeAmount > 0.0)
        {
            const double u    = ic1 / fluxScale;
            const double u2   = u * u;
            const double gEff = std::min (g0 * (1.0 + niFeAmount * (u2 / (1.0 + u2))), 6.31375);
            c1 = 1.0 / (1.0 + gEff * (gEff + k));
            c2 = gEff * c1;
            c3 = gEff * c2;
        }

        const double v3 = x - ic2;
        const double v1 = c1 * ic1 + c2 * v3;
        const double v2 = ic2 + c2 * ic1 + c3 * v3;
        ic1 = sanitizeSample (2.0 * v1 - ic1);
        ic2 = sanitizeSample (2.0 * v2 - ic2);
        return sanitizeSample (v2);
    }

    double V76PassiveEQ::resolveHighCutHz (HighCutOption option) noexcept
    {
        switch (option)
        {
            case HighCutOption::Flat:     return 0.0;
            case HighCutOption::Cut3kHz:  return 3000.0;
            case HighCutOption::Cut8kHz:  return 8000.0;
            case HighCutOption::Cut10kHz: return 10000.0;
            case HighCutOption::Cut12kHz: return 12000.0;
            case HighCutOption::Cut15kHz: return 15000.0;
        }
        return 0.0;
    }

    void V76PassiveEQ::prepare (double newSampleRate) noexcept
    {
        sampleRate = std::max (newSampleRate, 100.0);
        updateCoefficients (false);
        reset();
    }

    void V76PassiveEQ::reset() noexcept
    {
        bv516Stage1.reset();
        bv516Stage2.reset();
        bv517aHighCut.reset();
    }

    void V76PassiveEQ::configure (V76Model model,
                                  LowCutOption lowCut,
                                  HighCutOption highCut,
                                  InductorCore core) noexcept
    {
        if (model == currentModel
            && lowCut == currentLowCut
            && highCut == currentHighCut
            && core == currentCore)
        {
            return;
        }

        currentModel   = model;
        currentLowCut  = lowCut;
        currentHighCut = highCut;
        currentCore    = core;
        updateCoefficients (true);
    }

    void V76PassiveEQ::updateCoefficients (bool resetNewBands) noexcept
    {
        const bool wasL1 = lowCut1Enabled;
        const bool wasL2 = lowCut2Enabled;
        const bool wasH  = highCutEnabled;

        lowCut1Enabled = false;
        lowCut2Enabled = false;
        highCutEnabled = false;

        if (currentModel == V76Model::V76_M)
        {
            bv516Stage1.enabled   = false;
            bv516Stage2.enabled   = false;
            bv517aHighCut.enabled = false;
            return;
        }

        const double qLow  = (currentCore == InductorCore::NickelIron) ? 0.58 : 0.68;
        const double qHigh = (currentCore == InductorCore::NickelIron) ? 0.62 : 0.70;

        double fc1 = 80.0;
        double fc2 = 300.0;

        if (currentModel == V76Model::V76_80)
        {
            lowCut1Enabled = (currentLowCut == LowCutOption::Cut1 || currentLowCut == LowCutOption::Cut1Plus2);
            lowCut2Enabled = (currentLowCut == LowCutOption::Cut2 || currentLowCut == LowCutOption::Cut1Plus2);
            fc1 = 80.0;
            fc2 = 300.0;
        }
        else if (currentModel == V76Model::V76_120)
        {
            lowCut1Enabled = (currentLowCut == LowCutOption::Cut1 || currentLowCut == LowCutOption::Cut1Plus2);
            lowCut2Enabled = (currentLowCut == LowCutOption::Cut2 || currentLowCut == LowCutOption::Cut1Plus2);
            fc1 = 120.0;
            fc2 = 300.0;
        }
        else if (currentModel == V76Model::V76_S)
        {
            switch (currentLowCut)
            {
                case LowCutOption::Flat:      lowCut1Enabled = false; break;
                case LowCutOption::Cut1:      lowCut1Enabled = true; fc1 = 30.0;  break;
                case LowCutOption::Cut2:      lowCut1Enabled = true; fc1 = 60.0;  break;
                case LowCutOption::Cut1Plus2: lowCut1Enabled = true; fc1 = 120.0; break;
            }
        }

        bv516Stage1.enabled = lowCut1Enabled;
        bv516Stage2.enabled = lowCut2Enabled;

        if (lowCut1Enabled)
            bv516Stage1.setCutoff (fc1, qLow, sampleRate, currentCore, 0.35);
        if (lowCut2Enabled)
            bv516Stage2.setCutoff (fc2, qLow, sampleRate, currentCore, 0.35);

        const double fcHigh = resolveHighCutHz (currentHighCut);
        highCutEnabled = (fcHigh > 0.0);
        bv517aHighCut.enabled = highCutEnabled;
        if (highCutEnabled)
            bv517aHighCut.setCutoff (fcHigh, qHigh, sampleRate, currentCore, 0.50);

        if (resetNewBands)
        {
            if (!wasL1 && lowCut1Enabled) bv516Stage1.reset();
            if (!wasL2 && lowCut2Enabled) bv516Stage2.reset();
            if (!wasH  && highCutEnabled) bv517aHighCut.reset();
        }
    }

    double V76PassiveEQ::processSample (double input) noexcept
    {
        double y = sanitizeSample (input);
        if (lowCut1Enabled)
            y = bv516Stage1.processHP (y);
        if (lowCut2Enabled)
            y = bv516Stage2.processHP (y);
        if (highCutEnabled)
            y = bv517aHighCut.processLP (y);
        return y;
    }
}
