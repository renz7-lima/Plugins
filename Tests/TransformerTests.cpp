#include "DSP/Core/MathUtils.h"
#include "DSP/Transformers/BV511Transformer.h"
#include "DSP/Transformers/BV512Transformer.h"
#include "Parameters/ModelSpecs.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <vector>

namespace
{
    struct HarmonicMetrics
    {
        double gainDb = 0.0;
        double thdPct = 0.0;
        double h2Db   = -120.0;
        double h3Db   = -120.0;
    };

    template <typename Fn>
    HarmonicMetrics analyzeTone (Fn&& processSample,
                                 double freqHz,
                                 double amplitude,
                                 double sampleRate)
    {
        const int settleCycles  = std::max (8, static_cast<int> (std::ceil (freqHz * 0.15)));
        const int measureCycles = std::max (8, static_cast<int> (std::ceil (freqHz * 0.10)));
        const int measureLen    = std::max (128, static_cast<int> (std::llround (static_cast<double> (measureCycles) * sampleRate / freqHz)));
        const int settleLen     = std::max (128, static_cast<int> (std::llround (static_cast<double> (settleCycles)  * sampleRate / freqHz)));
        const double omega      = Solis::DSP::kTwoPi * static_cast<double> (measureCycles) / static_cast<double> (measureLen);

        for (int n = 0; n < settleLen; ++n)
            (void) processSample (amplitude * std::sin (omega * static_cast<double> (n)));

        std::vector<double> y (static_cast<std::size_t> (measureLen), 0.0);
        for (int n = 0; n < measureLen; ++n)
            y[static_cast<std::size_t> (n)] = processSample (amplitude * std::sin (omega * static_cast<double> (settleLen + n)));

        auto binMag = [&] (int harmonic) -> double
        {
            const int k = harmonic * measureCycles;
            if (k * 2 >= measureLen)
                return 0.0;

            double re = 0.0;
            double im = 0.0;
            const double wk = Solis::DSP::kTwoPi * static_cast<double> (k) / static_cast<double> (measureLen);
            for (int n = 0; n < measureLen; ++n)
            {
                const double s = y[static_cast<std::size_t> (n)];
                const double ang = wk * static_cast<double> (n);
                re += s * std::cos (ang);
                im -= s * std::sin (ang);
            }
            return (2.0 / static_cast<double> (measureLen)) * std::hypot (re, im);
        };

        const double h1 = binMag (1);
        const double h2 = binMag (2);
        const double h3 = binMag (3);
        const double h4 = binMag (4);
        const double h5 = binMag (5);
        const double harm = std::sqrt (h2 * h2 + h3 * h3 + h4 * h4 + h5 * h5);

        HarmonicMetrics m;
        m.gainDb = Solis::DSP::gainToDb (h1 / std::max (amplitude, 1.0e-12), -120.0);
        m.thdPct = 100.0 * harm / std::max (h1, 1.0e-12);
        m.h2Db   = Solis::DSP::gainToDb (h2 / std::max (h1, 1.0e-12), -120.0);
        m.h3Db   = Solis::DSP::gainToDb (h3 / std::max (h1, 1.0e-12), -120.0);
        return m;
    }

    HarmonicMetrics runBV511 (Solis::V76Model model, bool isMic, double freq, double amp, double fs = 192000.0)
    {
        Solis::DSP::BV511Transformer xf;
        xf.prepare (fs);
        xf.configure (model, isMic);
        return analyzeTone ([&] (double x) { return xf.processSample (x); }, freq, amp, fs);
    }

    HarmonicMetrics runBV512 (Solis::V76Model model, double freq, double amp, double fs = 192000.0)
    {
        Solis::DSP::BV512Transformer xf;
        xf.prepare (fs);
        xf.configure (model);
        return analyzeTone ([&] (double x) { return xf.processSample (x); }, freq, amp, fs);
    }
}

int main()
{
    bool ok = true;

    const auto low1k = runBV511 (Solis::V76Model::V76_80, true, 1000.0, 0.05);
    std::printf ("BV511 Low 1kHz: gain=%.3f dB  THD=%.4f%%\n", low1k.gainDb, low1k.thdPct);
    ok &= (std::abs (low1k.gainDb) < 0.2);
    ok &= (low1k.thdPct < 0.05);

    const auto hot40_511 = runBV511 (Solis::V76Model::V76_80, true, 40.0, 0.80);
    const auto hot1k_511 = runBV511 (Solis::V76Model::V76_80, true, 1000.0, 0.80);
    std::printf ("BV511 Hot(0.8): 40Hz THD=%.3f%% (H2=%.1f H3=%.1f)  1kHz THD=%.4f%%\n",
                 hot40_511.thdPct, hot40_511.h2Db, hot40_511.h3Db, hot1k_511.thdPct);
    ok &= (hot40_511.thdPct > 0.5 && hot40_511.thdPct > hot1k_511.thdPct * 10.0);

    const auto mid40_511 = runBV511 (Solis::V76Model::V76_80, true, 40.0, 0.60);
    const auto mid40_512 = runBV512 (Solis::V76Model::V76_80,       40.0, 0.60);
    std::printf ("Parity(0.6@40Hz): BV511 H2=%.1f H3=%.1f  BV512 H2=%.1f H3=%.1f\n",
                 mid40_511.h2Db, mid40_511.h3Db, mid40_512.h2Db, mid40_512.h3Db);
    ok &= (mid40_511.h3Db > mid40_511.h2Db + 20.0);
    ok &= (mid40_512.h2Db > mid40_511.h2Db + 20.0);

    const auto v76m_40 = runBV511 (Solis::V76Model::V76_M, true, 40.0, 0.60);
    std::printf ("V76/M vs V76/80 @40Hz(0.6): M=%.3f%%  80=%.3f%%\n", v76m_40.thdPct, mid40_511.thdPct);
    ok &= (v76m_40.thdPct < mid40_511.thdPct * 0.4);

    const auto hi18k_48k = runBV511 (Solis::V76Model::V76_80, true, 18000.0, 0.10, 48000.0);
    std::printf ("BV511 18kHz @48k(1x bypass): gain=%.3f dB\n", hi18k_48k.gainDb);
    ok &= (hi18k_48k.gainDb > -0.5 && hi18k_48k.gainDb < 0.5);

    Solis::DSP::BV511Transformer stressIn;
    Solis::DSP::BV512Transformer stressOut;
    stressIn.prepare (192000.0);
    stressOut.prepare (192000.0);
    stressIn.configure (Solis::V76Model::V76_80, true);
    stressOut.configure (Solis::V76Model::V76_80);

    bool finite = true;
    double maxAbs = 0.0;
    for (int i = 0; i < 8000; ++i)
    {
        const double x = 31.6 * std::sin (Solis::DSP::kTwoPi * 40.0 * static_cast<double> (i) / 192000.0);
        const double y = stressOut.processSample (stressIn.processSample (x));
        if (!std::isfinite (y))
            finite = false;
        maxAbs = std::max (maxAbs, std::abs (y));
    }
    std::printf ("Stress (+30dB@40Hz): finite=%s max|y|=%.2f\n", finite ? "true" : "false", maxAbs);
    ok &= finite;

    std::printf ("TransformerTests: %s\n", ok ? "ALL PASSED" : "FAILED");
    return ok ? 0 : 1;
}
