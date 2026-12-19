#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace Solis::DSP
{
    class LatencyCompensator
    {
    public:
        void prepare (std::size_t numChannels, std::size_t maxDelaySamples)
        {
            const std::size_t minSize = std::max<std::size_t> (maxDelaySamples + 1, 16);
            std::size_t cap = 1;
            while (cap < minSize)
                cap <<= 1;

            capacity = cap;
            mask     = cap - 1;
            maxDelay = cap - 1;
            buffers.assign (std::max<std::size_t> (numChannels, 1), std::vector<double> (capacity, 0.0));
            reset();
        }

        void setDelaySamples (std::size_t newDelay) noexcept
        {
            delaySamples = std::min (newDelay, maxDelay);
        }

        std::size_t getDelaySamples() const noexcept { return delaySamples; }

        void reset() noexcept
        {
            for (auto& chBuf : buffers)
                std::fill (chBuf.begin(), chBuf.end(), 0.0);
            writePos = 0;
        }

        inline double processSample (std::size_t channel, double input) noexcept
        {
            auto& chBuf = buffers[channel];
            chBuf[writePos] = input;
            const std::size_t readPos = (writePos + capacity - delaySamples) & mask;
            return chBuf[readPos];
        }

        inline void advance() noexcept
        {
            writePos = (writePos + 1) & mask;
        }

    private:
        std::vector<std::vector<double>> buffers;
        std::size_t capacity     = 16;
        std::size_t mask         = 15;
        std::size_t maxDelay     = 15;
        std::size_t delaySamples = 0;
        std::size_t writePos     = 0;
    };
}
