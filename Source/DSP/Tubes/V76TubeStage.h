#pragma once

namespace Solis::DSP
{
    struct PentodeParams
    {
        double gm            = 6.0;
        double negKnee       = 1.25;
        double posKnee       = 1.35;
        double asym          = 0.14;
        double gridThresh    = 0.55;
        double gridKneeWidth = 1.20;
    };

    class PentodeModel
    {
    public:
        void configure (const PentodeParams& newParams) noexcept;

        void evalStage (double vgk, double rail, double& vp, double& dvp) const noexcept;
        void evalGridClamp (double vgRaw, double& vgClamped, double& dvg) const noexcept;

        double getGm() const noexcept         { return params.gm; }
        double getScale() const noexcept      { return scale; }
        double getPosKnee() const noexcept    { return params.posKnee; }
        double getGridThresh() const noexcept { return params.gridThresh; }

    private:
        static void softplus (double z, double& outVal, double& outDeriv) noexcept;
        void evalRaw (double v, double rail, double& outVal, double& outDeriv) const noexcept;

        PentodeParams params;
        double sp0   = 0.0;
        double scale = 1.0;
    };

    class FeedbackTubePair
    {
    public:
        void prepare (double newSampleRate) noexcept;
        void configure (const PentodeParams& stageA,
                        const PentodeParams& stageB,
                        double feedbackBeta,
                        double inputDrive,
                        double biasShiftGain = 0.08,
                        double biasMax = 0.45) noexcept;
        void reset() noexcept;

        double processSample (double input, double rail, double& outSwingMag) noexcept;

        double getNominalClosedLoopGain() const noexcept { return acl; }

    private:
        PentodeModel tubeA;
        PentodeModel tubeB;

        double sampleRate   = 48000.0;
        double beta         = 0.22;
        double drive        = 1.0;
        double invDrive     = 1.0;
        double aol          = 1.0;
        double acl          = 1.0;
        double invAcl       = 1.0;
        double biasGain     = 0.08;
        double biasLimit    = 0.45;
        double attackCoeff  = 0.0;
        double releaseCoeff = 0.0;

        double cathodeBiasA = 0.0;
        double cathodeBiasB = 0.0;
    };
}
