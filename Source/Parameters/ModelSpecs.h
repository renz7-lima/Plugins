#pragma once

#include <array>
#include <cstddef>

namespace Solis
{
    // 12 pasos discretos reales del conmutador de ganancia del Telefunken V76
    inline constexpr std::array<float, 12> kV76GainStepsDb = {
        3.0f, 9.0f, 18.0f, 24.0f, 34.0f, 40.0f,
        46.0f, 52.0f, 58.0f, 64.0f, 70.0f, 76.0f
    };

    inline constexpr int kDefaultGainStepIndex = 2; // 18 dB
    inline constexpr float kOutputMuteFloorDb  = -60.0f;

    enum class V76Model        : int { V76_80 = 0, V76_120, V76_M, V76_S };
    enum class InputMode       : int { Line = 0, Mic };
    enum class InputPad        : int { Off = 0, Pad20dB, Pad28dB };
    enum class InputLoad       : int { LowZ = 0, HiZ, TenKOhm };
    enum class GainMode        : int { Stepped = 0, Continuous, Fine1dB };
    enum class MainsFreq       : int { Hz50 = 0, Hz60 };
    enum class CoreMode        : int { GyratorCapacitor = 0, Frohlich, Linear };
    enum class HighCutOption   : int { Flat = 0, Cut3kHz, Cut8kHz, Cut10kHz, Cut12kHz, Cut15kHz };
    enum class LowCutOption    : int { Flat = 0, Cut1, Cut2, Cut1Plus2 };
    enum class InductorCore    : int { Ferrite = 0, NickelIron };
    enum class FilterLocation  : int { AuthenticInterStage = 0, PostSaturation };
    enum class ChannelMode     : int { StereoLinked = 0, DualMono, MidSide };
    enum class DCBlockerMode   : int { Off = 0, Hz5, Hz10, Hz20 };
    enum class AutoGainMode    : int { Off = 0, Static, DynamicRMS, LockRef };
    enum class MeterSource     : int { In = 0, Out };
    enum class MeterMode       : int { VUMono = 0, VUDualLR, THD, IronFlux };
}
