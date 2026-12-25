#pragma once

#include "DSP/Transformers/TransformerCore.h"
#include "Parameters/ModelSpecs.h"

namespace Solis::DSP
{
    class BV511Transformer
    {
    public:
        void prepare (double newSampleRate) noexcept;
        void reset() noexcept;

        void configure (V76Model model, bool isMicMode) noexcept;
        double processSample (double input) noexcept;

    private:
        static TransformerCoreConfig buildConfig (V76Model model, bool isMicMode) noexcept;

        bool     initialized = false;
        V76Model currentModel = V76Model::V76_80;
        bool     currentMicMode = true;

        TransformerCore core;
    };
}
