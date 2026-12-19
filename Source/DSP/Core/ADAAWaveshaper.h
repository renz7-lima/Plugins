#pragma once

#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Solis::DSP
{
    class ADAAWaveshaper
    {
    public:
        enum class Shape { Tanh, SoftClip, HardClip };
        enum class Order { None, ADAA1, ADAA2 };

        void configure (Shape newShape, Order newOrder) noexcept
        {
            shape = newShape;
            order = newOrder;
            reset();
        }

        void reset() noexcept
        {
            x1 = 0.0;
            x2 = 0.0;
            f1Prev = 0.0;
            f2Prev1 = 0.0;
            f2Prev2 = 0.0;
            initialized = false;
        }

        inline double process (double x) noexcept
        {
            const double in = sanitizeSample (x);

            if (order == Order::None)
                return evalF (in);

            if (!initialized)
            {
                x1 = in;
                x2 = in;
                f1Prev  = evalF1 (in);
                f2Prev1 = (shape == Shape::Tanh) ? 0.0 : evalF2 (in);
                f2Prev2 = f2Prev1;
                initialized = true;
                return evalF (in);
            }

            if (order == Order::ADAA1 || shape == Shape::Tanh)
                return processADAA1 (in);

            return processADAA2 (in);
        }

    private:
        static constexpr double kTolerance = 1.0e-5;

        inline double evalF (double x) const noexcept
        {
            switch (shape)
            {
                case Shape::Tanh:     return std::tanh (x);
                case Shape::SoftClip: return x / std::sqrt (1.0 + x * x);
                case Shape::HardClip: return std::clamp (x, -1.0, 1.0);
            }
            return x;
        }

        inline double evalF1 (double x) const noexcept
        {
            switch (shape)
            {
                case Shape::Tanh:
                {
                    const double ax = std::abs (x);
                    return ax + std::log1p (std::exp (-2.0 * ax)) - std::numbers::ln2;
                }
                case Shape::SoftClip:
                    return std::sqrt (1.0 + x * x);
                case Shape::HardClip:
                {
                    const double ax = std::abs (x);
                    return (ax <= 1.0) ? (0.5 * x * x) : (ax - 0.5);
                }
            }
            return 0.0;
        }

        inline double evalF2 (double x) const noexcept
        {
            switch (shape)
            {
                case Shape::SoftClip:
                    return 0.5 * (x * std::sqrt (1.0 + x * x) + std::asinh (x));
                case Shape::HardClip:
                    if (std::abs (x) <= 1.0)
                        return (x * x * x) / 6.0;
                    if (x > 1.0)
                        return 0.5 * x * x - 0.5 * x + (1.0 / 6.0);
                    return -0.5 * x * x - 0.5 * x - (1.0 / 6.0);
                case Shape::Tanh:
                    return 0.0;
            }
            return 0.0;
        }

        inline double processADAA1 (double x) noexcept
        {
            const double f1Curr = evalF1 (x);
            const double dx = x - x1;
            const double y = (std::abs (dx) < kTolerance)
                ? evalF (0.5 * (x + x1))
                : (f1Curr - f1Prev) / dx;

            x1 = x;
            f1Prev = f1Curr;
            return sanitizeSample (y);
        }

        inline double processADAA2 (double x) noexcept
        {
            const double f2Curr = evalF2 (x);
            const double dx01 = x - x1;
            const double dx12 = x1 - x2;
            const double dx02 = x - x2;

            double y = 0.0;
            if (std::abs (dx02) < kTolerance)
            {
                const double xBar  = 0.5 * (x + x2);
                const double delta = xBar - x1;
                y = (std::abs (delta) < kTolerance)
                    ? evalF (0.5 * (xBar + x1))
                    : (2.0 / delta) * (evalF1 (xBar) - (evalF2 (xBar) - f2Prev1) / delta);
            }
            else
            {
                const double term1 = (std::abs (dx01) < kTolerance)
                    ? evalF1 (0.5 * (x + x1))
                    : (f2Curr - f2Prev1) / dx01;

                const double term2 = (std::abs (dx12) < kTolerance)
                    ? evalF1 (0.5 * (x1 + x2))
                    : (f2Prev1 - f2Prev2) / dx12;

                y = (2.0 / dx02) * (term1 - term2);
            }

            x2 = x1;
            x1 = x;
            f2Prev2 = f2Prev1;
            f2Prev1 = f2Curr;
            return sanitizeSample (y);
        }

        Shape  shape       = Shape::Tanh;
        Order  order       = Order::ADAA1;
        double x1          = 0.0;
        double x2          = 0.0;
        double f1Prev      = 0.0;
        double f2Prev1     = 0.0;
        double f2Prev2     = 0.0;
        bool   initialized = false;
    };
}
