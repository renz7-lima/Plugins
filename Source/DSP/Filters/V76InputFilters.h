#pragma once

#include "Parameters/ModelSpecs.h"

namespace Solis::DSP
{
    class V76InputFilters
    {
    public:
        void prepare (double newSampleRate) noexcept;
        void reset() noexcept;

        void configure (V76Model model, bool enabled) noexcept;
        double processSample (double input) noexcept;

        bool isActive() const noexcept { return active; }

    private:
        struct TptSvf
        {
            double g   = 0.0;
            double k   = 1.4142135623730951;
            double a1  = 0.0;
            double a2  = 0.0;
            double a3  = 0.0;
            double ic1 = 0.0;
            double ic2 = 0.0;

            void setCutoff (double cutoffHz, double q, double sampleRate) noexcept;
            void reset() noexcept;
            double processHP (double x) noexcept;
            double processLP (double x) noexcept;
        };

        void updateCoefficients() noexcept;

        double   sampleRate   = 48000.0;
        V76Model currentModel = V76Model::V76_80;
        bool     userEnabled  = true;
        bool     active       = true;

        TptSvf hpf40;
        TptSvf lpf15k;
    };
}
