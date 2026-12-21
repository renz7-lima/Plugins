#pragma once

#include "DSP/Core/MathUtils.h"
#include "DSP/Tubes/TubeParameters.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Solis::DSP
{
    struct TubeCondition
    {
        double plateEmissionScale  = 1.0;
        double screenEmissionScale = 1.0;
        double biasOffsetVolts     = 0.0;
        double effectiveBPlusVolts = 220.0;
    };

    class TubeStageState
    {
    public:
        void prepare (double sampleRate, const PentodeParams& tubeParams, std::uint64_t seed) noexcept
        {
            fs = std::max (sampleRate, 100.0);
            params = tubeParams;

            // Tolerancias fijas por válvula para Component Spread (deterministas en L/R)
            std::uint64_t rng = seed ^ 0x9E3779B97F4A7C15ull;
            spreadPlateFactor  = nextSigned (rng) * 0.06;  // ±6 %
            spreadScreenFactor = nextSigned (rng) * 0.08;  // ±8 %
            spreadBiasVolts    = nextSigned (rng) * 0.08;  // ±80 mV

            // Constante de tiempo lenta del filtro de fuente B+ (~45 ms)
            sagCoeff = 1.0 - std::exp (-1.0 / (0.045 * fs));
            noiseState = (seed != 0u) ? seed : 0xD1B54A32D192ED03ull;
            reset();
        }

        void reset() noexcept
        {
            filteredCurrentDelta = 0.0;
            humPhase = 0.0;
        }

        // Calcula factores efectivos para la etapa a partir de los controles APVTS
        TubeCondition computeCondition (double biasPercent,
                                        double agingPercent,
                                        double bPlusVolts,
                                        double sagPercent,
                                        double spreadPercent,
                                        double quiescentCurrentAmps,
                                        double instantaneousCurrentAmps,
                                        double railImpedanceOhm = 1200.0) noexcept
        {
            TubeCondition cond;

            // Aging: 0% = NOS fuerte, 25% = Nominal, 100% = EOL
            const double aNorm = std::clamp (agingPercent * 0.01, 0.0, 1.0);
            double emA = 1.0;
            double emS = 1.0;
            if (aNorm <= 0.25)
            {
                const double t = aNorm / 0.25;
                emA = params.nosPlateScale  + (1.0 - params.nosPlateScale)  * t;
                emS = params.nosScreenScale + (1.0 - params.nosScreenScale) * t;
            }
            else
            {
                const double t = (aNorm - 0.25) / 0.75;
                emA = 1.0 + (params.eolPlateScale  - 1.0) * t;
                emS = 1.0 + (params.eolScreenScale - 1.0) * t;
            }

            const double sp = std::clamp (spreadPercent * 0.01, 0.0, 1.0);
            cond.plateEmissionScale  = std::max (0.2, emA * (1.0 + sp * spreadPlateFactor));
            cond.screenEmissionScale = std::max (0.2, emS * (1.0 + sp * spreadScreenFactor));

            // Bias/Asymmetry: desplaza ligeramente vg1k (±0.45 V) más micro-spread
            cond.biasOffsetVolts = std::clamp (biasPercent * 0.01, -1.0, 1.0) * 0.45
                                 + sp * spreadBiasVolts;

            // Supply Sag: caída de tensión anódica por exceso de corriente (solo positivo o bidireccional suave)
            const double iDelta = instantaneousCurrentAmps - quiescentCurrentAmps;
            filteredCurrentDelta = sanitizeSample (filteredCurrentDelta + sagCoeff * (iDelta - filteredCurrentDelta));
            const double sagScale = std::clamp (sagPercent * 0.01, 0.0, 1.0);
            const double sagDrop  = std::clamp (filteredCurrentDelta * railImpedanceOhm * sagScale, -6.0, 28.0);
            cond.effectiveBPlusVolts = std::clamp (bPlusVolts - sagDrop, 160.0, 260.0);

            return cond;
        }

        // Genera una muestra de ruido térmico + hum residual referida a la entrada (Voltios)
        inline double generateNoiseHumVolts (bool enabled,
                                             double noiseLevelDb,
                                             double mainsFreqHz,
                                             double referenceBandwidthHz = 20000.0) noexcept
        {
            if (!enabled)
                return 0.0;

            constexpr double kBoltzmann = 1.380649e-23;
            constexpr double kTempK     = 290.0;

            // Ruido blanco aproximadamente gaussiano (suma de 3 uniformes en [-1, 1], varianza = 1)
            const double u1 = nextSigned (noiseState);
            const double u2 = nextSigned (noiseState);
            const double u3 = nextSigned (noiseState);
            const double gauss = (u1 + u2 + u3);

            const double thermalRms = std::sqrt (4.0 * kBoltzmann * kTempK * params.eqNoiseResOhm * referenceBandwidthHz);

            humPhase += (kTwoPi * mainsFreqHz) / fs;
            if (humPhase >= kTwoPi)
                humPhase -= kTwoPi;

            // Fundamental de red + rizado de rectificación (2.º armónico) + toque sutil de 3.º
            const double humWave = 0.65 * std::sin (humPhase)
                                 + 0.30 * std::sin (2.0 * humPhase + 0.4)
                                 + 0.05 * std::sin (3.0 * humPhase + 0.9);
            const double hum = params.humVoltsRms * kSqrt2 * humWave;

            // Escalado relativo a -90 dB (valor por defecto del parámetro)
            const double userTrim = dbToGain (noiseLevelDb + 90.0);
            return sanitizeSample ((thermalRms * gauss + hum) * userTrim);
        }

    private:
        static inline std::uint64_t xorshift64Star (std::uint64_t& state) noexcept
        {
            state ^= state >> 12;
            state ^= state << 25;
            state ^= state >> 27;
            return state * 0x2545F4914F6CDD1Dull;
        }

        static inline double nextSigned (std::uint64_t& state) noexcept
        {
            const std::uint64_t r = xorshift64Star (state) >> 11; // 53 bits
            return static_cast<double> (r) * (2.0 / 9007199254740992.0) - 1.0;
        }

        PentodeParams params               = kEF804SParams;
        double        fs                   = 48000.0;
        double        sagCoeff             = 0.0005;
        double        filteredCurrentDelta = 0.0;
        double        humPhase             = 0.0;
        double        spreadPlateFactor    = 0.0;
        double        spreadScreenFactor   = 0.0;
        double        spreadBiasVolts      = 0.0;
        std::uint64_t noiseState           = 0xD1B54A32D192ED03ull;
    };
}
