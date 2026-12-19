#pragma once

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>

namespace Solis::DSP
{
    inline constexpr double kTwoPi      = 2.0 * std::numbers::pi;
    inline constexpr double kSqrt2      = std::numbers::sqrt2;
    inline constexpr double kInvSqrt2   = 1.0 / std::numbers::sqrt2;
    // pi / (2 * sqrt(2)) ≈ 1.1107207345 -> rectificación media de onda senoidal a RMS real
    inline constexpr double kRectToRms  = std::numbers::pi / (2.0 * std::numbers::sqrt2);
    // +4 dBu nominal = 0.7745967 * 10^(4/20) = 1.2277 Vrms -> pico = Vrms * sqrt(2) ≈ 1.7362 Vpk
    inline constexpr double kPlus4dBuPeakVolts = 1.736228;

    // Limpieza branchless IEEE-754: convierte NaN, Inf y denormals en +0.0
    inline float sanitizeSample (float x) noexcept
    {
        const auto bits  = std::bit_cast<std::uint32_t> (x);
        const auto exp   = bits & 0x7F800000u;
        const auto valid = static_cast<std::uint32_t> ((exp < 0x7F800000u) && (exp > 0u));
        const auto mask  = std::uint32_t { 0 } - valid;
        return std::bit_cast<float> (bits & mask);
    }

    inline double sanitizeSample (double x) noexcept
    {
        const auto bits  = std::bit_cast<std::uint64_t> (x);
        const auto exp   = bits & 0x7FF0000000000000ull;
        const auto valid = static_cast<std::uint64_t> ((exp < 0x7FF0000000000000ull) && (exp > 0ull));
        const auto mask  = std::uint64_t { 0 } - valid;
        return std::bit_cast<double> (bits & mask);
    }

    template <typename SampleType>
    inline void sanitizeBuffer (SampleType* samples, std::size_t numSamples) noexcept
    {
        for (std::size_t i = 0; i < numSamples; ++i)
            samples[i] = sanitizeSample (samples[i]);
    }

    // Aproximación racional Padé de tanh(x) continua en C2
    template <typename SampleType>
    inline SampleType rationalTanh (SampleType x) noexcept
    {
        constexpr auto kLimit = static_cast<SampleType> (3.0);
        constexpr auto kOne   = static_cast<SampleType> (1.0);
        constexpr auto k27    = static_cast<SampleType> (27.0);
        constexpr auto k9     = static_cast<SampleType> (9.0);

        if (x < -kLimit)
            return -kOne;
        if (x > kLimit)
            return kOne;

        const auto x2 = x * x;
        return x * (k27 + x2) / (k27 + k9 * x2);
    }

    inline double dbToGain (double db) noexcept
    {
        return std::pow (10.0, db * 0.05);
    }

    inline double gainToDb (double gain, double floorDb = -120.0) noexcept
    {
        const double floorGain = dbToGain (floorDb);
        return (gain <= floorGain) ? floorDb : (20.0 * std::log10 (gain));
    }

    // Conversión calibrada: un tono senoidal pico en vuRefDbfs equivale a 0 VU (+4 dBu)
    inline double dbfsSampleToVoltsPeak (double sample, double vuRefDbfs = -18.0) noexcept
    {
        const double refPeakLinear = dbToGain (vuRefDbfs);
        return (sample / std::max (refPeakLinear, 1.0e-12)) * kPlus4dBuPeakVolts;
    }

    inline double voltsPeakToDbfsSample (double voltsPeak, double vuRefDbfs = -18.0) noexcept
    {
        const double refPeakLinear = dbToGain (vuRefDbfs);
        return (voltsPeak / kPlus4dBuPeakVolts) * refPeakLinear;
    }
}
