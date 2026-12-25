#pragma once

#include "DSP/Transformers/TransformerCore.h"
#include "Parameters/ModelSpecs.h"

namespace Solis::DSP
{
    class BV512Transformer
    {
    public:
        void prepare (double newSampleRate) noexcept;
        void reset() noexcept;

        void configure (V76Model model) noexcept;
        double processSample (double input) noexcept;

    private:
        static TransformerCoreConfig buildConfig (V76Model model) noexcept;

        bool     initialized  = false;
        V76Model currentModel = V76Model::V76_80;

        TransformerCore core;
    };
}
