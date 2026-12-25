#include "DSP/Transformers/BV512Transformer.h"

namespace Solis::DSP
{
    TransformerCoreConfig BV512Transformer::buildConfig (V76Model model) noexcept
    {
        TransformerCoreConfig cfg;

        switch (model)
        {
            case V76Model::V76_80:
            case V76Model::V76_120:
                cfg.coreCutoffHz = 15.0;
                cfg.driveGain    = 1.15;
                cfg.gamma3       = 5.0;
                cfg.gamma5       = 1.2;
                cfg.phiBias      = 0.030;
                cfg.hystCoercive = 0.035;
                cfg.hystSlope    = 0.12;
                cfg.resonanceHz  = 23000.0;
                cfg.resonanceQ   = 0.74;
                break;

            case V76Model::V76_S:
                cfg.coreCutoffHz = 11.0;
                cfg.driveGain    = 1.05;
                cfg.gamma3       = 3.6;
                cfg.gamma5       = 0.7;
                cfg.phiBias      = 0.015;
                cfg.hystCoercive = 0.024;
                cfg.hystSlope    = 0.08;
                cfg.resonanceHz  = 28000.0;
                cfg.resonanceQ   = 0.70;
                break;

            case V76Model::V76_M:
                cfg.coreCutoffHz = 8.0;
                cfg.driveGain    = 0.90;
                cfg.gamma3       = 1.0;
                cfg.gamma5       = 0.12;
                cfg.phiBias      = 0.0;
                cfg.hystCoercive = 0.008;
                cfg.hystSlope    = 0.025;
                cfg.resonanceHz  = 35000.0;
                cfg.resonanceQ   = 0.65;
                break;
        }

        return cfg;
    }

    void BV512Transformer::prepare (double newSampleRate) noexcept
    {
        core.configure (buildConfig (currentModel));
        core.prepare (newSampleRate);
        initialized = true;
    }

    void BV512Transformer::reset() noexcept
    {
        core.reset();
    }

    void BV512Transformer::configure (V76Model model) noexcept
    {
        if (initialized && model == currentModel)
            return;

        currentModel = model;
        initialized  = true;
        core.configure (buildConfig (currentModel));
    }

    double BV512Transformer::processSample (double input) noexcept
    {
        return core.processSample (input);
    }
}
