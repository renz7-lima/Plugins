#pragma once

#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Solis::DSP
{
    struct TransformerCoreConfig
    {
        double coreCutoffHz = 12.0;
        double driveGain    = 1.0;
        double gamma3       = 4.0;
        double gamma5       = 0.8;
        double phiBias      = 0.0;
        double hystCoercive = 0.025;
        double hystSlope    = 0.08;
        double resonanceHz  = 24000.0;
        double resonanceQ   = 0.82;
    };

    class TransformerCore
    {
    public:
        void prepare (double newSampleRate) noexcept
        {
            sampleRate = std::max (newSampleRate, 100.0);
            updateCoefficients();
            reset();
        }

        void configure (const TransformerCoreConfig& newConfig) noexcept
        {
            config = newConfig;
            updateCoefficients();
        }

        void reset() noexcept
        {
            fluxState = 0.0;
            phiPrev   = 0.0;
            hIrrState = 0.0;
            svfIc1    = 0.0;
            svfIc2    = 0.0;
        }

        double processSample (double input) noexcept
        {
            const double x      = sanitizeSample (input);
            const double vDrive = x * driveGain;
            const double rhs    = fluxState + gCore * vDrive;

            double phi = std::clamp (rhs / (1.0 + gCore * (1.0 + kh)), -kMaxFlux, kMaxFlux);
            double hIrrNext = hIrrState;

            for (int iter = 0; iter < 6; ++iter)
            {
                double iAn  = 0.0;
                double diAn = 1.0;
                evalAnhysteretic (phi, iAn, diAn);

                double dhIrr = 0.0;
                hIrrNext = evalHysteresis (phi, dhIrr);

                const double iMag = iAn + hIrrNext;
                const double f    = phi + gCore * iMag - rhs;
                const double df   = 1.0 + gCore * (diAn + dhIrr);
                const double step = std::clamp (f / std::max (df, 1.0e-6), -2.0, 2.0);
                phi = std::clamp (phi - step, -kMaxFlux, kMaxFlux);

                if (std::abs (step) < 1.0e-9)
                    break;
            }

            double dhIrrFinal = 0.0;
            hIrrNext = evalHysteresis (phi, dhIrrFinal);

            const double vMagDrive = (gCore > 1.0e-12)
                                       ? ((phi - fluxState) / gCore)
                                       : vDrive;

            fluxState = sanitizeSample (std::clamp (2.0 * phi - fluxState, -kMaxFlux, kMaxFlux));
            phiPrev   = sanitizeSample (phi);
            hIrrState = sanitizeSample (std::clamp (hIrrNext, -hc, hc));

            const double vMag = sanitizeSample (vMagDrive * invDriveGain);
            return processParasiticLP (vMag);
        }

    private:
        static constexpr double kMaxFlux = 6.0;

        void updateCoefficients() noexcept
        {
            const double safeFs = std::max (sampleRate, 100.0);

            driveGain    = std::max (config.driveGain, 1.0e-4);
            invDriveGain = 1.0 / driveGain;
            gamma3       = std::max (config.gamma3, 0.0);
            gamma5       = std::max (config.gamma5, 0.0);
            phiBias      = std::clamp (config.phiBias, -0.5, 0.5);
            hc           = std::max (config.hystCoercive, 0.0);
            kh           = std::max (config.hystSlope, 0.0);
            hystRate     = (hc > 1.0e-6 && kh > 0.0) ? (kh / hc) : 0.0;

            const double b2 = phiBias * phiBias;
            invKLin = 1.0 / (1.0 + 3.0 * gamma3 * b2 + 5.0 * gamma5 * b2 * b2);

            const double fc = std::clamp (config.coreCutoffHz, 0.5, 0.40 * safeFs);
            gCore = std::tan (std::numbers::pi * fc / safeFs) / (1.0 + kh);

            if (config.resonanceHz >= 0.44 * safeFs)
            {
                svfActive = false;
                svfIc1    = 0.0;
                svfIc2    = 0.0;
            }
            else
            {
                svfActive = true;
                const double fr = std::clamp (config.resonanceHz, 10.0, 0.44 * safeFs);
                const double g  = std::tan (std::numbers::pi * fr / safeFs);
                const double k  = 1.0 / std::max (config.resonanceQ, 0.2);
                svfA1 = 1.0 / (1.0 + g * (g + k));
                svfA2 = g * svfA1;
                svfA3 = g * svfA2;
            }
        }

        void evalAnhysteretic (double phi, double& iAn, double& diAn) const noexcept
        {
            const double u    = phi + phiBias;
            const double u2   = u * u;
            const double b2   = phiBias * phiBias;
            const double raw  = u + gamma3 * u2 * u + gamma5 * u2 * u2 * u;
            const double base = phiBias + gamma3 * b2 * phiBias + gamma5 * b2 * b2 * phiBias;
            iAn  = (raw - base) * invKLin;
            diAn = (1.0 + 3.0 * gamma3 * u2 + 5.0 * gamma5 * u2 * u2) * invKLin;
        }

        double evalHysteresis (double phi, double& dhIrr) const noexcept
        {
            if (hystRate <= 0.0)
            {
                dhIrr = 0.0;
                return 0.0;
            }

            const double dPhi  = phi - phiPrev;
            const double s     = (dPhi >= 0.0) ? 1.0 : -1.0;
            const double expo  = std::exp (-hystRate * std::abs (dPhi));
            const double hNext = std::clamp (s * hc + (hIrrState - s * hc) * expo, -hc, hc);
            dhIrr = std::max (0.0, hystRate * (hc - s * hNext));
            return hNext;
        }

        double processParasiticLP (double x) noexcept
        {
            if (!svfActive)
                return x;

            const double v3 = x - svfIc2;
            const double v1 = svfA1 * svfIc1 + svfA2 * v3;
            const double v2 = svfIc2 + svfA2 * svfIc1 + svfA3 * v3;
            svfIc1 = sanitizeSample (2.0 * v1 - svfIc1);
            svfIc2 = sanitizeSample (2.0 * v2 - svfIc2);
            return sanitizeSample (v2);
        }

        TransformerCoreConfig config;
        double sampleRate = 48000.0;

        double driveGain    = 1.0;
        double invDriveGain = 1.0;
        double gamma3       = 4.0;
        double gamma5       = 0.8;
        double phiBias      = 0.0;
        double invKLin      = 1.0;
        double hc           = 0.025;
        double kh           = 0.08;
        double hystRate     = 3.2;
        double gCore        = 0.0;

        double fluxState = 0.0;
        double phiPrev   = 0.0;
        double hIrrState = 0.0;

        bool   svfActive = false;
        double svfA1     = 0.0;
        double svfA2     = 0.0;
        double svfA3     = 0.0;
        double svfIc1    = 0.0;
        double svfIc2    = 0.0;
    };
}
