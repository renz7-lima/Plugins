#pragma once

#include <atomic>

namespace Solis::DSP
{
    struct MeterBridge
    {
        std::atomic<float> vuInLeftDb      { -60.0f };
        std::atomic<float> vuInRightDb     { -60.0f };
        std::atomic<float> vuOutLeftDb     { -60.0f };
        std::atomic<float> vuOutRightDb    { -60.0f };
        std::atomic<float> peakInDb        { -120.0f };
        std::atomic<float> peakOutDb       { -120.0f };
        std::atomic<float> thdPercent      { 0.0f };
        std::atomic<float> ironFluxPercent { 0.0f };
        std::atomic<int>   latencySamples  { 0 };
        std::atomic<int>   activeOsFactor  { 1 };

        void reset() noexcept
        {
            vuInLeftDb.store      (-60.0f,  std::memory_order_relaxed);
            vuInRightDb.store     (-60.0f,  std::memory_order_relaxed);
            vuOutLeftDb.store     (-60.0f,  std::memory_order_relaxed);
            vuOutRightDb.store    (-60.0f,  std::memory_order_relaxed);
            peakInDb.store        (-120.0f, std::memory_order_relaxed);
            peakOutDb.store       (-120.0f, std::memory_order_relaxed);
            thdPercent.store      (0.0f,    std::memory_order_relaxed);
            ironFluxPercent.store (0.0f,    std::memory_order_relaxed);
        }
    };
}
