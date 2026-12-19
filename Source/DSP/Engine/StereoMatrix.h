#pragma once

#include "Parameters/ModelSpecs.h"

namespace Solis::DSP
{
    struct StereoMatrix
    {
        static inline void encode (ChannelMode mode, double& ch0, double& ch1) noexcept
        {
            if (mode == ChannelMode::MidSide)
            {
                const double mid  = 0.5 * (ch0 + ch1);
                const double side = 0.5 * (ch0 - ch1);
                ch0 = mid;
                ch1 = side;
            }
        }

        static inline void decode (ChannelMode mode, double& ch0, double& ch1) noexcept
        {
            if (mode == ChannelMode::MidSide)
            {
                const double left  = ch0 + ch1;
                const double right = ch0 - ch1;
                ch0 = left;
                ch1 = right;
            }
        }
    };
}
