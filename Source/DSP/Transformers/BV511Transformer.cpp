#include "DSP/Transformers/BV511Transformer.h"

namespace Solis::DSP
{
    TransformerCoreConfig BV511Transformer::buildConfig (V76Model model, bool isMicMode) noexcept
    {
        TransformerCoreConfig cfg;

        switch (model)
        {
            case V76Model::V76_80:
            case V76Model::V76_120:
                cfg.coreCutoffHz = 12.0;
                cfg.driveGain    = isMicMode ? 1.00 : 0.65;
                cfg.gamma3       = 4.0;
                cfg.gamma5       = 0.8;
                cfg.phiBias      = 0.0;
                cfg.hystCoercive = isMicMode ? 0.025 : 0.018;
                cfg.hystSlope    = isMicMode ? 0.08  : 0.05;
                cfg.resonanceHz  = isMicMode ? 24000.0 : 27000.0;
                cfg.resonanceQ   = isMicMode ? 0.85    : 0.72;
                break;

            case V76Model::V76_S:
                cfg.coreCutoffHz = 10.0;
                cfg.driveGain    = isMicMode ? 0.95 : 0.62;
                cfg.gamma3       = 3.0;
                cfg.gamma5       = 0.5;
                cfg.phiBias      = 0.0;
                cfg.hystCoercive = isMicMode ? 0.020 : 0.014;
                cfg.hystSlope    = isMicMode ? 0.06  : 0.04;
                cfg.resonanceHz  = isMicMode ? 28000.0 : 30000.0;
                cfg.resonanceQ   = isMicMode ? 0.78    : 0.70;
                break;

            case V76Model::V76_M:
                cfg.coreCutoffHz = 7.0;
                cfg.driveGain    = isMicMode ? 0.85 : 0.58;
                cfg.gamma3       = 0.8;
                cfg.gamma5       = 0.1;
                cfg.phiBias      = 0.0;
                cfg.hystCoercive = 0.006;
                cfg.hystSlope    = 0.02;
                cfg.resonanceHz  = 34000.0;
                cfg.resonanceQ   = 0.65;
                break;
        }

        return cfg;
    }

    void BV511Transformer::prepare (double newSampleRate) noexcept
    {
        core.configure (buildConfig (currentModel, currentMicMode));
        core.prepare (newSampleRate);
        initialized = true;
    }

    void BV511Transformer::reset() noexcept
    {
        core.reset();
    }

    void BV511Transformer::configure (V76Model model, bool isMicMode) noexcept
    {
        if (initialized && model == currentModel && isMicMode == currentMicMode)
            return;

        currentModel   = model;
        currentMicMode = isMicMode;
        initialized    = true;
        core.configure (buildConfig (currentModel, currentMicMode));
    }

    double BV511Transformer::processSample (double input) noexcept
    {
        return core.processSample (input);
    }
}
