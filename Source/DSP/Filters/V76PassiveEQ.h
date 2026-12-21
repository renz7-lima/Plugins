#pragma once

#include "Parameters/ModelSpecs.h"

namespace Solis::DSP
{
    class V76PassiveEQ
    {
    public:
        void prepare (double newSampleRate) noexcept;
        void reset() noexcept;

        void configure (V76Model model,
                        LowCutOption lowCut,
                        HighCutOption highCut,
                        InductorCore core) noexcept;

        double processSample (double input) noexcept;

        bool isLowCut1Active() const noexcept { return lowCut1Enabled; }
        bool isLowCut2Active() const noexcept { return lowCut2Enabled; }
        bool isHighCutActive() const noexcept { return highCutEnabled; }

    private:
        struct InductorSvf
        {
            bool   enabled    = false;
            double g0         = 0.0;
            double k          = 1.4705882352941178;
            double a1         = 0.0;
            double a2         = 0.0;
            double a3         = 0.0;
            double ic1        = 0.0;
            double ic2        = 0.0;
            double niFeAmount = 0.0;
            double fluxScale  = 1.0;

            void setCutoff (double cutoffHz, double q, double sampleRate,
                            InductorCore core, double fluxRef) noexcept;
            void reset() noexcept;
            double processHP (double x) noexcept;
            double processLP (double x) noexcept;
        };

        void updateCoefficients (bool resetNewBands) noexcept;
        static double resolveHighCutHz (HighCutOption option) noexcept;

        double        sampleRate     = 48000.0;
        V76Model      currentModel   = V76Model::V76_80;
        LowCutOption  currentLowCut  = LowCutOption::Flat;
        HighCutOption currentHighCut = HighCutOption::Flat;
        InductorCore  currentCore    = InductorCore::Ferrite;

        bool lowCut1Enabled = false;
        bool lowCut2Enabled = false;
        bool highCutEnabled = false;

        InductorSvf bv516Stage1;
        InductorSvf bv516Stage2;
        InductorSvf bv517aHighCut;
    };
}
