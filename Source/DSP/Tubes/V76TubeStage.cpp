#include "DSP/Tubes/V76TubeStage.h"

#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace Solis::DSP
{
    namespace
    {
        constexpr double kKc            = 1.6;
        constexpr double kB0            = 1.35;
        constexpr double kAsymSlope     = 0.55;
        constexpr double kNegSwingRatio = 1.25;
        constexpr double kMinRail       = 0.25;
    }

    void PentodeModel::softplus (double z, double& outVal, double& outDeriv) noexcept
    {
        if (z > 20.0)
        {
            outVal   = z;
            outDeriv = 1.0;
            return;
        }

        if (z < -20.0)
        {
            const double e = std::exp (z);
            outVal   = e;
            outDeriv = e;
            return;
        }

        const double e = std::exp (z);
        outVal   = std::log1p (e);
        outDeriv = e / (1.0 + e);
    }

    void PentodeModel::configure (const PentodeParams& newParams) noexcept
    {
        params.gm            = std::max (newParams.gm, 1.0e-3);
        params.negKnee       = std::max (newParams.negKnee, 0.05);
        params.posKnee       = std::max (newParams.posKnee, 0.05);
        params.asym          = std::clamp (newParams.asym, -0.25, 0.25);
        params.gridThresh    = std::max (newParams.gridThresh, 0.10);
        params.gridKneeWidth = std::max (newParams.gridKneeWidth, 0.10);

        double dummyDeriv = 0.0;
        softplus (kKc * kB0, sp0, dummyDeriv);

        double v0 = 0.0;
        double d0 = 1.0;
        evalRaw (0.0, 1.0, v0, d0);
        scale = params.gm / std::max (d0, 1.0e-6);
    }

    void PentodeModel::evalRaw (double v, double rail, double& outVal, double& outDeriv) const noexcept
    {
        const double s = v / params.negKnee;
        double spv  = 0.0;
        double dspv = 0.0;
        softplus (kKc * (s + kB0), spv, dspv);

        const double iCut  = (spv - sp0) / kKc;
        const double diCut = dspv / params.negKnee;

        const double t    = std::tanh (kAsymSlope * iCut);
        const double dt   = kAsymSlope * (1.0 - t * t);
        const double iNl  = iCut * (1.0 + params.asym * t);
        const double diNl = std::max (0.0, diCut * (1.0 + params.asym * (t + iCut * dt)));

        const double effPos = std::max (params.posKnee * std::max (rail, kMinRail), 0.05);
        const double p      = (iNl >= 0.0) ? effPos : (effPos * kNegSwingRatio);
        const double th     = std::tanh (iNl / p);

        outVal   = p * th;
        outDeriv = (1.0 - th * th) * diNl;
    }

    void PentodeModel::evalStage (double vgk, double rail, double& vp, double& dvp) const noexcept
    {
        double val  = 0.0;
        double dval = 0.0;
        evalRaw (vgk, rail, val, dval);
        vp  = -scale * val;
        dvp = -scale * dval;
    }

    void PentodeModel::evalGridClamp (double vgRaw, double& vgClamped, double& dvg) const noexcept
    {
        if (vgRaw <= params.gridThresh)
        {
            vgClamped = vgRaw;
            dvg       = 1.0;
            return;
        }

        const double th = std::tanh ((vgRaw - params.gridThresh) / params.gridKneeWidth);
        vgClamped = params.gridThresh + params.gridKneeWidth * th;
        dvg       = 1.0 - th * th;
    }

    void FeedbackTubePair::prepare (double newSampleRate) noexcept
    {
        sampleRate   = std::max (newSampleRate, 100.0);
        attackCoeff  = 1.0 - std::exp (-1.0 / (0.008 * sampleRate));
        releaseCoeff = 1.0 - std::exp (-1.0 / (0.090 * sampleRate));
        reset();
    }

    void FeedbackTubePair::configure (const PentodeParams& stageA,
                                      const PentodeParams& stageB,
                                      double feedbackBeta,
                                      double inputDrive,
                                      double biasShiftGain,
                                      double biasMax) noexcept
    {
        tubeA.configure (stageA);
        tubeB.configure (stageB);

        beta      = std::max (feedbackBeta, 0.0);
        drive     = std::max (inputDrive, 1.0e-4);
        invDrive  = 1.0 / drive;
        biasGain  = std::max (biasShiftGain, 0.0);
        biasLimit = std::max (biasMax, 0.0);

        aol    = tubeA.getGm() * tubeB.getGm();
        acl    = aol / (1.0 + beta * aol);
        invAcl = 1.0 / std::max (acl, 1.0e-6);
    }

    void FeedbackTubePair::reset() noexcept
    {
        cathodeBiasA = 0.0;
        cathodeBiasB = 0.0;
    }

    double FeedbackTubePair::processSample (double input, double rail, double& outSwingMag) noexcept
    {
        const double x        = sanitizeSample (input);
        const double vin      = x * drive;
        const double safeRail = std::max (rail, kMinRail);
        const double maxOut   = tubeB.getScale() * tubeB.getPosKnee() * 1.4 * safeRail;

        double vout = std::clamp (vin * acl, -maxOut, maxOut);

        for (int iter = 0; iter < 8; ++iter)
        {
            const double vgaRaw = vin - beta * vout - cathodeBiasA;
            double vga  = 0.0;
            double dvga = 1.0;
            tubeA.evalGridClamp (vgaRaw, vga, dvga);

            double va  = 0.0;
            double dva = 0.0;
            tubeA.evalStage (vga, safeRail, va, dva);

            const double vgbRaw = va - cathodeBiasB;
            double vgb  = 0.0;
            double dvgb = 1.0;
            tubeB.evalGridClamp (vgbRaw, vgb, dvgb);

            double vb  = 0.0;
            double dvb = 0.0;
            tubeB.evalStage (vgb, safeRail, vb, dvb);

            const double f    = vout - vb;
            const double df   = 1.0 + beta * (dvb * dvgb * dva * dvga);
            const double step = std::clamp (f / std::max (df, 1.0), -maxOut, maxOut);

            vout = std::clamp (vout - step, -maxOut, maxOut);
            if (std::abs (step) < 1.0e-8 * (1.0 + std::abs (vout)))
                break;
        }

        const double vgaRaw = vin - beta * vout - cathodeBiasA;
        double vga  = 0.0;
        double dvga = 1.0;
        tubeA.evalGridClamp (vgaRaw, vga, dvga);

        double va  = 0.0;
        double dva = 0.0;
        tubeA.evalStage (vga, safeRail, va, dva);

        const double vgbRaw = va - cathodeBiasB;

        const double targetA = std::min (biasLimit, biasGain * std::max (0.0, vgaRaw - tubeA.getGridThresh()));
        const double targetB = std::min (biasLimit, biasGain * std::max (0.0, vgbRaw - tubeB.getGridThresh()));

        const double coeffA = (targetA > cathodeBiasA) ? attackCoeff : releaseCoeff;
        const double coeffB = (targetB > cathodeBiasB) ? attackCoeff : releaseCoeff;

        cathodeBiasA = sanitizeSample (cathodeBiasA + coeffA * (targetA - cathodeBiasA));
        cathodeBiasB = sanitizeSample (cathodeBiasB + coeffB * (targetB - cathodeBiasB));

        outSwingMag = std::abs (vout);
        return sanitizeSample ((vout * invAcl) * invDrive);
    }
}
