#pragma once

#include "DSP/Core/MathUtils.h"
#include "DSP/Tubes/V76TubeStage.h"
#include "Parameters/ModelSpecs.h"

namespace Solis::DSP
{
    class V76Amplifier
    {
    public:
        void prepare (double newSampleRate) noexcept;
        void reset() noexcept;

        void configure (V76Model model) noexcept;

        double processSample (double input) noexcept;

        template <typename InterStageFn>
        double processSample (double input, InterStageFn&& interStage) noexcept
        {
            double swing12 = 0.0;
            const double y12 = pair12.processSample (input, railVoltage, swing12);

            const double coupled = sanitizeSample (hpGain * (y12 - hpX1) + hpCoeff * hpY1);
            hpX1 = sanitizeSample (y12);
            hpY1 = coupled;

            const double inter = sanitizeSample (interStage (coupled));

            double swing34 = 0.0;
            const double y34 = pair34.processSample (inter, railVoltage, swing34);

            updateRailSag (swing12, swing34);
            return y34;
        }

        double getRailVoltage() const noexcept { return railVoltage; }

    private:
        void applyModelSpecs (V76Model model) noexcept;
        void updateRailSag (double swing12, double swing34) noexcept;

        bool     initialized  = false;
        V76Model currentModel = V76Model::V76_80;

        double sampleRate      = 48000.0;
        double hpCoeff         = 0.9996;
        double hpGain          = 0.9998;
        double hpX1            = 0.0;
        double hpY1            = 0.0;

        double sagAmount       = 0.08;
        double sagThreshold    = 1.20;
        double sagAttackCoeff  = 0.0;
        double sagReleaseCoeff = 0.0;
        double sagEnv          = 0.0;
        double railVoltage     = 1.0;

        FeedbackTubePair pair12;
        FeedbackTubePair pair34;
    };
}
