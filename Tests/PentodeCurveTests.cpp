#include "DSP/Tubes/PentodeModel.h"
#include "DSP/Tubes/TubeParameters.h"
#include "DSP/Tubes/TubeStageState.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace
{
    struct CurvePoint
    {
        double va;
        double vg1;
        double vg2;
        double iaMilliAmps;
    };

    constexpr std::array<CurvePoint, 33> kEF804SCurve = {{
        {250.0,  0.0, 140.0, 7.65}, {250.0, -0.5, 140.0, 6.42}, {250.0, -1.0, 140.0, 5.20},
        {250.0, -1.5, 140.0, 4.05}, {250.0, -2.0, 140.0, 3.00}, {250.0, -2.5, 140.0, 2.08},
        {250.0, -3.0, 140.0, 1.32}, {250.0, -3.5, 140.0, 0.74}, {250.0, -4.0, 140.0, 0.34},
        {250.0, -4.5, 140.0, 0.12}, {250.0, -5.0, 140.0, 0.03},
        {250.0, -1.0, 180.0, 7.80}, {250.0, -2.0, 180.0, 5.20}, {250.0, -3.0, 180.0, 3.00},
        {250.0, -4.0, 180.0, 1.35},
        {250.0,  0.0, 100.0, 4.90}, {250.0, -1.0, 100.0, 2.90}, {250.0, -2.0, 100.0, 1.30},
        {250.0, -3.0, 100.0, 0.30},
        {250.0,  0.0,  60.0, 2.40}, {250.0, -1.0,  60.0, 1.00}, {250.0, -2.0,  60.0, 0.15},
        { 25.0,  0.0, 140.0, 6.45}, { 50.0,  0.0, 140.0, 7.25}, {100.0,  0.0, 140.0, 7.52},
        {200.0,  0.0, 140.0, 7.62}, {400.0,  0.0, 140.0, 7.75},
        { 50.0, -1.0, 140.0, 4.95}, {100.0, -1.0, 140.0, 5.12}, {350.0, -1.0, 140.0, 5.28},
        { 50.0, -2.0, 140.0, 2.85}, {100.0, -2.0, 140.0, 2.93}, {500.0, -2.0, 140.0, 3.12}
    }};

    constexpr std::array<CurvePoint, 24> kE83FCurve = {{
        {210.0,      0.0,    120.0,    34.00}, {210.0,     -0.5,    120.0,    27.50},
        {210.0,     -1.0,    120.0,    21.30}, {210.0,     -1.5,    120.0,    15.30},
        {208.0035,  -1.9965, 118.0035, 10.00}, {210.0,     -2.5,    120.0,     5.70},
        {210.0,     -3.0,    120.0,     2.80}, {210.0,     -3.5,    120.0,     1.30},
        {210.0,     -4.0,    120.0,     0.55}, {208.2,     -1.8,    108.68,    8.30},
        {210.0,      0.0,    150.0,    46.00}, {210.0,     -1.0,    150.0,    31.00},
        {210.0,     -2.0,    150.0,    18.00}, {210.0,     -3.0,    150.0,     8.50},
        {210.0,     -4.0,    150.0,     3.00}, {210.0,     -5.0,    150.0,     0.80},
        { 20.0,      0.0,    120.0,    24.00}, { 40.0,      0.0,    120.0,    30.50},
        { 80.0,      0.0,    120.0,    32.50}, {150.0,      0.0,    120.0,    33.50},
        {250.0,      0.0,    120.0,    34.50}, { 50.0,     -2.0,    120.0,     9.20},
        {100.0,     -2.0,    120.0,     9.60}, {300.0,     -2.0,    120.0,    10.35}
    }};

    template <std::size_t N>
    double computeRmse (const Solis::DSP::PentodeParams& p, const std::array<CurvePoint, N>& pts) noexcept
    {
        double sumSq = 0.0;
        for (const auto& pt : pts)
        {
            const auto ev = Solis::DSP::PentodeModel::evaluate (p, pt.va, pt.vg1, pt.vg2);
            const double err = ev.ip * 1.0e3 - pt.iaMilliAmps;
            sumSq += err * err;
        }
        return std::sqrt (sumSq / static_cast<double> (N));
    }

    double checkJacobian (const Solis::DSP::PentodeParams& p, double va, double vg1, double vg2) noexcept
    {
        constexpr double h = 1.0e-6;
        const auto ev = Solis::DSP::PentodeModel::evaluate (p, va, vg1, vg2);

        const double fdPa  = (Solis::DSP::PentodeModel::evaluate (p, va + h, vg1, vg2).ip
                            - Solis::DSP::PentodeModel::evaluate (p, va - h, vg1, vg2).ip) / (2.0 * h);
        const double fdPg1 = (Solis::DSP::PentodeModel::evaluate (p, va, vg1 + h, vg2).ip
                            - Solis::DSP::PentodeModel::evaluate (p, va, vg1 - h, vg2).ip) / (2.0 * h);
        const double fdPg2 = (Solis::DSP::PentodeModel::evaluate (p, va, vg1, vg2 + h).ip
                            - Solis::DSP::PentodeModel::evaluate (p, va, vg1, vg2 - h).ip) / (2.0 * h);
        const double fdSg1 = (Solis::DSP::PentodeModel::evaluate (p, va, vg1 + h, vg2).is
                            - Solis::DSP::PentodeModel::evaluate (p, va, vg1 - h, vg2).is) / (2.0 * h);
        const double fdSg2 = (Solis::DSP::PentodeModel::evaluate (p, va, vg1, vg2 + h).is
                            - Solis::DSP::PentodeModel::evaluate (p, va, vg1, vg2 - h).is) / (2.0 * h);
        const double fdGg1 = (Solis::DSP::PentodeModel::evaluate (p, va, vg1 + h, vg2).ig
                            - Solis::DSP::PentodeModel::evaluate (p, va, vg1 - h, vg2).ig) / (2.0 * h);

        return std::max ({
            std::abs (ev.dip_dva  - fdPa),
            std::abs (ev.dip_dvg1 - fdPg1),
            std::abs (ev.dip_dvg2 - fdPg2),
            std::abs (ev.dis_dvg1 - fdSg1),
            std::abs (ev.dis_dvg2 - fdSg2),
            std::abs (ev.dig_dvg1 - fdGg1)
        });
    }

    bool checkCohenContinuity (const Solis::DSP::PentodeParams& p) noexcept
    {
        constexpr double eps = 1.0e-5;
        for (const double boundary : { p.gridVy - p.gridKn, p.gridVy + p.gridKn })
        {
            double igL = 0.0, digL = 0.0, igR = 0.0, digR = 0.0;
            Solis::DSP::PentodeModel::evalGridCurrent (p, boundary - eps, igL, digL);
            Solis::DSP::PentodeModel::evalGridCurrent (p, boundary + eps, igR, digR);
            if (std::abs (igR - igL) > 1.0e-6 || std::abs (digR - digL) > 1.0e-6)
                return false;
        }
        return true;
    }
}

int main()
{
    bool ok = true;

    // 1. EF804S nominal (250 V, -2 V, 140 V)
    const auto efNom = Solis::DSP::PentodeModel::evaluate (Solis::DSP::kEF804SParams, 250.0, -2.0, 140.0);
    const double efRi = 1.0 / (efNom.dip_dva * 1.0e6);
    const double efRmse = computeRmse (Solis::DSP::kEF804SParams, kEF804SCurve);
    std::printf ("EF804S Nom: Ia=%.3f mA Ig2=%.3f mA S=%.3f mA/V Ri=%.3f MOhm RMSE=%.4f mA\n",
                 efNom.ip * 1e3, efNom.is * 1e3, efNom.dip_dvg1 * 1e3, efRi, efRmse);

    ok &= std::abs (efNom.ip * 1e3 - 3.0) < 0.05;
    ok &= std::abs (efNom.is * 1e3 - 0.6) < 0.02;
    ok &= std::abs (efNom.dip_dvg1 * 1e3 - 2.0) < 0.05;
    ok &= std::abs (efRi - 2.0) < 0.10;
    ok &= efRmse < 0.15;

    // 2. E83F nominal (208.0035 V, -1.9965 V, 118.0035 V)
    const auto e83Nom = Solis::DSP::PentodeModel::evaluate (Solis::DSP::kE83FParams, 208.0035, -1.9965, 118.0035);
    const double e83Ri = 1.0 / (e83Nom.dip_dva * 1.0e6);
    const double e83Rmse = computeRmse (Solis::DSP::kE83FParams, kE83FCurve);
    std::printf ("E83F   Nom: Ia=%.3f mA Ig2=%.3f mA S=%.3f mA/V Ri=%.3f MOhm RMSE=%.4f mA\n",
                 e83Nom.ip * 1e3, e83Nom.is * 1e3, e83Nom.dip_dvg1 * 1e3, e83Ri, e83Rmse);

    ok &= std::abs (e83Nom.ip * 1e3 - 10.0) < 0.25;
    ok &= std::abs (e83Nom.is * 1e3 - 2.1) < 0.05;
    ok &= std::abs (e83Nom.dip_dvg1 * 1e3 - 9.0) < 0.15;
    ok &= std::abs (e83Ri - 0.5) < 0.05;
    ok &= e83Rmse < 0.55;

    // 3. E83F aging (NOS 0% y EOL 100%)
    Solis::DSP::TubeStageState state;
    state.prepare (48000.0, Solis::DSP::kE83FParams, 12345u);
    const auto condNos = state.computeCondition (0.0, 0.0,   220.0, 0.0, 0.0, 0.012, 0.012);
    const auto condEol = state.computeCondition (0.0, 100.0, 220.0, 0.0, 0.0, 0.012, 0.012);
    const auto e83Nos = Solis::DSP::PentodeModel::evaluate (Solis::DSP::kE83FParams, 208.0035, -1.9965, 118.0035,
                                                            condNos.plateEmissionScale, condNos.screenEmissionScale);
    const auto e83Eol = Solis::DSP::PentodeModel::evaluate (Solis::DSP::kE83FParams, 208.0035, -1.9965, 118.0035,
                                                            condEol.plateEmissionScale, condEol.screenEmissionScale);
    std::printf ("E83F   NOS: Ia=%.2f mA Ig2=%.2f mA S=%.2f mA/V | EOL: Ia=%.2f mA Ig2=%.2f mA S=%.2f mA/V\n",
                 e83Nos.ip * 1e3, e83Nos.is * 1e3, e83Nos.dip_dvg1 * 1e3,
                 e83Eol.ip * 1e3, e83Eol.is * 1e3, e83Eol.dip_dvg1 * 1e3);

    ok &= (e83Nos.ip * 1e3 > 10.9 && e83Nos.ip * 1e3 < 11.5);
    ok &= (e83Eol.ip * 1e3 > 6.7  && e83Eol.ip * 1e3 < 7.2);

    // 4. Jacobiano analítico vs diferencias finitas centrales
    const double jMax = std::max ({
        checkJacobian (Solis::DSP::kEF804SParams, 250.0, -2.0,    140.0),
        checkJacobian (Solis::DSP::kE83FParams,   208.0, -1.9965, 118.0),
        checkJacobian (Solis::DSP::kEF804SParams,  18.0, -0.5,    140.0),
        checkJacobian (Solis::DSP::kEF804SParams, 200.0, -6.0,    140.0)
    });
    std::printf ("Max |J_ana - J_fd| = %.3e\n", jMax);
    ok &= (jMax < 1.0e-9);

    // 5. Continuidad C1 de Cohen (ambos tubos)
    const bool cohenOk = checkCohenContinuity (Solis::DSP::kEF804SParams)
                      && checkCohenContinuity (Solis::DSP::kE83FParams);
    std::printf ("Cohen C1 continuity: %s\n", cohenOk ? "PASS" : "FAIL");
    ok &= cohenOk;

    // 6. Capacitancias reales de pentodo (< 0.1 pF, lejos de 2.4 pF de triodo)
    ok &= (Solis::DSP::kEF804SParams.cga <= 0.002e-12 && Solis::DSP::kE83FParams.cga <= 0.015e-12);

    std::printf ("PentodeCurveTests: %s\n", ok ? "ALL PASSED" : "FAILED");
    return ok ? 0 : 1;
}
