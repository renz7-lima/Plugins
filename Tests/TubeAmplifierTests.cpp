#include "DSP/Core/MathUtils.h"
#include "DSP/Filters/V76PassiveEQ.h"
#include "DSP/Tubes/V76Amplifier.h"
#include "Parameters/ModelSpecs.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <vector>

namespace
{
    struct AmpMetrics
    {
        double gainDb      = 0.0;
        double thdPct      = 0.0;
        double h2Db        = -120.0;
        double h3Db        = -120.0;
        double railVoltage = 1.0;
    };

    template <typename Fn>
    AmpMetrics analyzeTone (Fn&& processSample,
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
                const double s   = y[static_cast<std::size_t> (n)];
                const double ang = wk * static_cast<double> (n);
                re += s * std::cos (ang);
                im -= s * std::sin (ang);
            }
            return (2.0 / static_cast<double> (measureLen)) * std::hypot (re, im);
        };

        const double h1   = binMag (1);
        const double h2   = binMag (2);
        const double h3   = binMag (3);
        const double h4   = binMag (4);
        const double h5   = binMag (5);
        const double harm = std::sqrt (h2 * h2 + h3 * h3 + h4 * h4 + h5 * h5);

        AmpMetrics m;
        m.gainDb = Solis::DSP::gainToDb (h1 / std::max (amplitude, 1.0e-12), -120.0);
        m.thdPct = 100.0 * harm / std::max (h1, 1.0e-12);
        m.h2Db   = Solis::DSP::gainToDb (h2 / std::max (h1, 1.0e-12), -120.0);
        m.h3Db   = Solis::DSP::gainToDb (h3 / std::max (h1, 1.0e-12), -120.0);
        return m;
    }

    AmpMetrics runModel (Solis::V76Model model, double freq, double amp, double fs = 192000.0)
    {
        Solis::DSP::V76Amplifier engine;
        engine.prepare (fs);
        engine.configure (model);
        auto m = analyzeTone ([&] (double x) { return engine.processSample (x); }, freq, amp, fs);
        m.railVoltage = engine.getRailVoltage();
        return m;
    }
}

int main()
{
    bool ok = true;

    const auto low80  = runModel (Solis::V76Model::V76_80,  1000.0, 0.02);
    const auto low120 = runModel (Solis::V76Model::V76_120, 1000.0, 0.02);
    const auto lowS   = runModel (Solis::V76Model::V76_S,   1000.0, 0.02);
    const auto lowM   = runModel (Solis::V76Model::V76_M,   1000.0, 0.02);
    std::printf ("Low(0.02@1kHz): 80=%.3fdB/%.4f%%  120=%.3fdB/%.4f%%  S=%.3fdB/%.4f%%  M=%.3fdB/%.4f%%\n",
                 low80.gainDb, low80.thdPct, low120.gainDb, low120.thdPct,
                 lowS.gainDb, lowS.thdPct, lowM.gainDb, lowM.thdPct);
    ok &= (std::abs (low80.gainDb)  < 0.1 && low80.thdPct  < 0.10);
    ok &= (std::abs (low120.gainDb) < 0.1 && low120.thdPct < 0.10);
    ok &= (std::abs (lowS.gainDb)   < 0.1 && lowS.thdPct   < 0.05);
    ok &= (std::abs (lowM.gainDb)   < 0.1 && lowM.thdPct   < 0.02);

    const auto mid80  = runModel (Solis::V76Model::V76_80,  1000.0, 0.50);
    const auto mid120 = runModel (Solis::V76Model::V76_120, 1000.0, 0.50);
    const auto midS   = runModel (Solis::V76Model::V76_S,   1000.0, 0.50);
    const auto midM   = runModel (Solis::V76Model::V76_M,   1000.0, 0.50);
    std::printf ("Mid(0.50@1kHz) THD: 80=%.3f%%  120=%.3f%%  S=%.3f%%  M=%.3f%%\n",
                 mid80.thdPct, mid120.thdPct, midS.thdPct, midM.thdPct);
    ok &= (mid80.thdPct > mid120.thdPct && mid120.thdPct > midS.thdPct && midS.thdPct > midM.thdPct);

    const auto warm80 = runModel (Solis::V76Model::V76_80, 1000.0, 0.25);
    const auto hot80  = runModel (Solis::V76Model::V76_80, 1000.0, 4.00);
    std::printf ("NFB bloom(V76/80): 0.25 H2=%.1f H3=%.1f  4.00 H2=%.1f H3=%.1f THD=%.2f%%\n",
                 warm80.h2Db, warm80.h3Db, hot80.h2Db, hot80.h3Db, hot80.thdPct);
    ok &= (warm80.h2Db > warm80.h3Db + 10.0);
    ok &= (hot80.h3Db  > hot80.h2Db  + 10.0);

    const auto sag80 = runModel (Solis::V76Model::V76_80, 100.0, 4.00);
    const auto sagM  = runModel (Solis::V76Model::V76_M,  100.0, 4.00);
    std::printf ("B+ rail sag(4.0@100Hz): 80=%.4f  M=%.4f\n", sag80.railVoltage, sagM.railVoltage);
    ok &= (sag80.railVoltage < 0.96 && sagM.railVoltage > sag80.railVoltage);

    Solis::DSP::V76Amplifier ampInter;
    Solis::DSP::V76PassiveEQ eqInter;
    ampInter.prepare (192000.0);
    eqInter.prepare (192000.0);
    ampInter.configure (Solis::V76Model::V76_80);
    eqInter.configure (Solis::V76Model::V76_80, Solis::LowCutOption::Cut1, Solis::HighCutOption::Flat, Solis::InductorCore::Ferrite);
    const auto interM = analyzeTone (
        [&] (double x) { return ampInter.processSample (x, [&] (double s) { return eqInter.processSample (s); }); },
        60.0, 2.0, 192000.0);

    Solis::DSP::V76Amplifier ampPost;
    Solis::DSP::V76PassiveEQ eqPost;
    ampPost.prepare (192000.0);
    eqPost.prepare (192000.0);
    ampPost.configure (Solis::V76Model::V76_80);
    eqPost.configure (Solis::V76Model::V76_80, Solis::LowCutOption::Cut1, Solis::HighCutOption::Flat, Solis::InductorCore::Ferrite);
    const auto postM = analyzeTone (
        [&] (double x) { return eqPost.processSample (ampPost.processSample (x)); },
        60.0, 2.0, 192000.0);
    std::printf ("EQ placement(2.0@60Hz): InterStage THD=%.2f%%  PostOutput THD=%.2f%%\n",
                 interM.thdPct, postM.thdPct);
    ok &= (std::isfinite (interM.thdPct) && std::isfinite (postM.thdPct) && std::abs (interM.thdPct - postM.thdPct) > 0.25);

    Solis::DSP::V76Amplifier stress;
    stress.prepare (192000.0);
    stress.configure (Solis::V76Model::V76_80);
    bool finite = true;
    double maxAbs = 0.0;
    for (int n = 0; n < 8000; ++n)
    {
        const double f = (n < 4000) ? 100.0 : 10000.0;
        const double x = 63.1 * std::sin (Solis::DSP::kTwoPi * f * static_cast<double> (n) / 192000.0);
        const double y = stress.processSample (x);
        if (!std::isfinite (y))
            finite = false;
        maxAbs = std::max (maxAbs, std::abs (y));
    }
    const double saggedRail = stress.getRailVoltage();
    for (int n = 0; n < 120000; ++n)
        (void) stress.processSample (0.0);
    const double recoveredRail = stress.getRailVoltage();

    std::printf ("Stress(+36dB): finite=%s max|y|=%.3f rail=%.4f->%.4f\n",
                 finite ? "true" : "false", maxAbs, saggedRail, recoveredRail);
    ok &= (finite && maxAbs < 3.0 && recoveredRail > 0.99);

    std::printf ("TubeAmplifierTests: %s\n", ok ? "ALL PASSED" : "FAILED");
    return ok ? 0 : 1;
}
