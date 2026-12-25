#include "DSP/Tubes/V76Amplifier.h"

#include <algorithm>
#include <cmath>

namespace Solis::DSP
{
    void V76Amplifier::applyModelSpecs (V76Model model) noexcept
    {
        PentodeParams v1;
        PentodeParams v2;
        PentodeParams v3;
        PentodeParams v4;

        double beta12  = 0.22;
        double drive12 = 1.15;
        double beta34  = 0.18;
        double drive34 = 1.25;

        switch (model)
        {
            case V76Model::V76_80:
                v1 = { 5.8, 1.25, 1.35, 0.14, 0.55, 1.20 };
                v2 = { 6.2, 1.20, 1.30, 0.16, 0.55, 1.20 };
                v3 = { 6.0, 1.18, 1.28, 0.15, 0.55, 1.20 };
                v4 = { 5.2, 1.40, 1.55, 0.22, 0.60, 1.20 };
                beta12    = 0.22;
                drive12   = 1.15;
                beta34    = 0.18;
                drive34   = 1.25;
                sagAmount = 0.080;
                break;

            case V76Model::V76_120:
                v1 = { 5.9, 1.28, 1.38, 0.12, 0.56, 1.20 };
                v2 = { 6.2, 1.24, 1.34, 0.14, 0.56, 1.20 };
                v3 = { 6.1, 1.22, 1.32, 0.13, 0.56, 1.20 };
                v4 = { 5.3, 1.45, 1.62, 0.19, 0.62, 1.20 };
                beta12    = 0.25;
                drive12   = 1.12;
                beta34    = 0.21;
                drive34   = 1.22;
                sagAmount = 0.065;
                break;

            case V76Model::V76_S:
                v1 = { 6.0, 1.35, 1.45, 0.10, 0.58, 1.20 };
                v2 = { 6.2, 1.30, 1.40, 0.11, 0.58, 1.20 };
                v3 = { 6.2, 1.28, 1.38, 0.10, 0.58, 1.20 };
                v4 = { 5.4, 1.50, 1.70, 0.16, 0.65, 1.20 };
                beta12    = 0.30;
                drive12   = 1.10;
                beta34    = 0.26;
                drive34   = 1.18;
                sagAmount = 0.050;
                break;

            case V76Model::V76_M:
                v1 = { 6.5, 1.50, 1.65, 0.05, 0.65, 1.20 };
                v2 = { 6.5, 1.48, 1.65, 0.05, 0.65, 1.20 };
                v3 = { 6.5, 1.45, 1.60, 0.05, 0.65, 1.20 };
                v4 = { 5.8, 1.75, 2.00, 0.08, 0.72, 1.20 };
                beta12    = 0.45;
                drive12   = 0.95;
                beta34    = 0.40;
                drive34   = 1.00;
                sagAmount = 0.025;
                break;
        }

        pair12.configure (v1, v2, beta12, drive12);
        pair34.configure (v3, v4, beta34, drive34);
    }

    void V76Amplifier::prepare (double newSampleRate) noexcept
    {
        sampleRate = std::max (newSampleRate, 100.0);

        constexpr double kInterStageHpHz = 3.0;
        hpCoeff = std::exp (-kTwoPi * kInterStageHpHz / sampleRate);
        hpGain  = 0.5 * (1.0 + hpCoeff);

        sagAttackCoeff  = 1.0 - std::exp (-1.0 / (0.015 * sampleRate));
        sagReleaseCoeff = 1.0 - std::exp (-1.0 / (0.110 * sampleRate));

        pair12.prepare (sampleRate);
        pair34.prepare (sampleRate);

        applyModelSpecs (currentModel);
        initialized = true;
        reset();
    }

    void V76Amplifier::reset() noexcept
    {
        pair12.reset();
        pair34.reset();
        hpX1        = 0.0;
        hpY1        = 0.0;
        sagEnv      = 0.0;
        railVoltage = 1.0;
    }

    void V76Amplifier::configure (V76Model model) noexcept
    {
        if (initialized && model == currentModel)
            return;

        currentModel = model;
        initialized  = true;
        applyModelSpecs (currentModel);
    }

    void V76Amplifier::updateRailSag (double swing12, double swing34) noexcept
    {
        const double demand = std::max (0.0, 0.25 * swing12 + 0.75 * swing34 - sagThreshold);
        const double coeff  = (demand > sagEnv) ? sagAttackCoeff : sagReleaseCoeff;
        sagEnv      = sanitizeSample (sagEnv + coeff * (demand - sagEnv));
        railVoltage = std::clamp (1.0 - sagAmount * std::tanh (0.35 * sagEnv), 0.75, 1.0);
    }

    double V76Amplifier::processSample (double input) noexcept
    {
        return processSample (input, [] (double inter) noexcept { return inter; });
    }
}
