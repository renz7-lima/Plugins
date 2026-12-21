#pragma once

#include "DSP/Tubes/TubeParameters.h"

#include <algorithm>
#include <cmath>

namespace Solis::DSP
{
    struct PentodeEval
    {
        double ip       = 0.0; // Corriente de ánodo (A)
        double is       = 0.0; // Corriente de pantalla g2 (A)
        double ig       = 0.0; // Corriente de grilla g1 (A)

        // Jacobiano analítico exacto para Newton-Raphson
        double dip_dva  = 0.0;
        double dip_dvg1 = 0.0;
        double dip_dvg2 = 0.0;
        double dis_dvg1 = 0.0;
        double dis_dvg2 = 0.0;
        double dig_dvg1 = 0.0;
    };

    class PentodeModel
    {
    public:
        static inline void evalGridCurrent (const PentodeParams& p,
                                            double vg1k,
                                            double& ig,
                                            double& dig_dvg1) noexcept
        {
            const double kn  = std::max (p.gridKn,  1.0e-6);
            const double rgk = std::max (p.gridRgk, 1.0);
            const double v1  = p.gridVy - kn;
            const double v2  = p.gridVy + kn;

            if (vg1k < v1)
            {
                ig       = 0.0;
                dig_dvg1 = 0.0;
                return;
            }

            if (vg1k <= v2)
            {
                // Forma cuadrática exacta C1: evita el error de signo en el término constante
                const double a = 1.0 / (4.0 * kn * rgk);
                const double d = vg1k - v1;
                ig       = a * d * d;
                dig_dvg1 = 2.0 * a * d;
                return;
            }

            ig       = (vg1k - p.gridVy) / rgk;
            dig_dvg1 = 1.0 / rgk;
        }

        static inline PentodeEval evaluate (const PentodeParams& p,
                                            double vpk,
                                            double vg1k,
                                            double vg2k,
                                            double plateEmissionScale = 1.0,
                                            double screenEmissionScale = 1.0) noexcept
        {
            PentodeEval out;

            constexpr double kMinVg2 = 1.0e-3;
            constexpr double kMinE1  = 1.0e-12;

            const double vg2Eff = std::max (vg2k, kMinVg2);
            const double kg1Eff = std::max (p.kg1 / std::max (plateEmissionScale,  1.0e-3), 1.0e-6);
            const double kg2Eff = std::max (p.kg2 / std::max (screenEmissionScale, 1.0e-3), 1.0e-6);
            const double kp     = std::max (p.kp,  1.0e-3);
            const double kvb    = std::max (p.kvb, 1.0e-3);
            const double mu     = std::max (p.mu,  1.0e-3);

            // Softplus y sigmoide numéricamente estables (sin overflow de exp)
            const double u = kp * ((1.0 / mu) + (vg1k / vg2Eff));
            double sp  = 0.0;
            double sig = 0.0;
            if (u >= 0.0)
            {
                const double eu = std::exp (-u);
                sp  = u + std::log1p (eu);
                sig = 1.0 / (1.0 + eu);
            }
            else
            {
                const double eu = std::exp (u);
                sp  = std::log1p (eu);
                sig = eu / (1.0 + eu);
            }

            const double e1     = std::max ((vg2Eff / kp) * sp, kMinE1);
            const double e1Pow  = std::pow (e1, p.ex);
            const double de1Pow = p.ex * e1Pow / e1;

            const double de1_dvg1 = sig;
            const double de1_dvg2 = (vg2k > kMinVg2) ? ((sp / kp) - (vg1k / vg2Eff) * sig) : 0.0;

            const double vaEff     = std::max (vpk, 0.0);
            const double vaNorm    = vaEff / kvb;
            const double atanTerm  = 2.0 * std::atan (vaNorm); // (1 + sgn(E1)) * atan(v_pk / kvb), E1 > 0
            const double earlyTerm = (p.kp2 > 0.0) ? (1.0 + vaEff / p.kp2) : 1.0;

            out.ip = (e1Pow / kg1Eff) * atanTerm * earlyTerm;
            out.is =  e1Pow / kg2Eff;

            const double dip_de1 = (de1Pow / kg1Eff) * atanTerm * earlyTerm;
            out.dip_dvg1 = dip_de1 * de1_dvg1;
            out.dip_dvg2 = dip_de1 * de1_dvg2;

            if (vpk > 0.0)
            {
                const double datan_dva  = 2.0 / (kvb * (1.0 + vaNorm * vaNorm));
                const double dearly_dva = (p.kp2 > 0.0) ? (1.0 / p.kp2) : 0.0;
                out.dip_dva = (e1Pow / kg1Eff) * (datan_dva * earlyTerm + atanTerm * dearly_dva);
            }
            else
            {
                out.dip_dva = 0.0;
            }

            const double dis_de1 = de1Pow / kg2Eff;
            out.dis_dvg1 = dis_de1 * de1_dvg1;
            out.dis_dvg2 = dis_de1 * de1_dvg2;

            evalGridCurrent (p, vg1k, out.ig, out.dig_dvg1);
            return out;
        }
    };
}
