#pragma once

namespace Solis::ParamIDs
{
    // 1. Header
    inline constexpr const char* bypass              = "bypass";
    inline constexpr const char* deltaListen         = "delta_listen";

    // 2. Input
    inline constexpr const char* v76Model            = "v76_model";
    inline constexpr const char* inputMode           = "input_mode";
    inline constexpr const char* inputPad            = "input_pad";
    inline constexpr const char* inputTrimDb         = "input_trim_db";
    inline constexpr const char* inputLoad           = "input_load";
    inline constexpr const char* polarityInvert      = "polarity_invert";
    inline constexpr const char* vuRefDbfs           = "vu_ref_dbfs";

    // 3. Tubes & Preamp
    inline constexpr const char* gainMode            = "gain_mode";
    inline constexpr const char* gainStep            = "gain_step";
    inline constexpr const char* gainDb              = "gain_db";
    inline constexpr const char* tubeBias            = "tube_bias";
    inline constexpr const char* tubeAging           = "tube_aging";
    inline constexpr const char* bPlusVolts          = "b_plus_volts";
    inline constexpr const char* supplySag           = "supply_sag";
    inline constexpr const char* componentSpread     = "component_spread";
    inline constexpr const char* noiseEnabled        = "noise_enabled";
    inline constexpr const char* noiseLevelDb        = "noise_level_db";
    inline constexpr const char* mainsFreq           = "mains_freq";

    // 4. Transformers / Iron
    inline constexpr const char* coreMode            = "core_mode";
    inline constexpr const char* inIronDrive         = "in_iron_drive";
    inline constexpr const char* outIronDrive        = "out_iron_drive";
    inline constexpr const char* ironDriveLink       = "iron_drive_link";
    inline constexpr const char* chokeDamping        = "choke_damping";
    inline constexpr const char* transformerOnly     = "transformer_only";

    // 5. Passive Filters
    inline constexpr const char* inputFixedFilters   = "input_fixed_filters";
    inline constexpr const char* highCut             = "high_cut";
    inline constexpr const char* lowCut              = "low_cut";
    inline constexpr const char* inductorCore        = "inductor_core";
    inline constexpr const char* filterLocation      = "filter_location";

    // 6. Stereo / Mix / DC
    inline constexpr const char* channelMode         = "channel_mode";
    inline constexpr const char* mixPercent          = "mix_percent";
    inline constexpr const char* dryPhaseMatch       = "dry_phase_match";
    inline constexpr const char* dcBlockerHz         = "dc_blocker_hz";

    // 7. Output & Auto-Gain
    inline constexpr const char* outputLevelDb       = "output_level_db";
    inline constexpr const char* autoGainMode        = "auto_gain_mode";
    inline constexpr const char* gainLevelLink       = "gain_level_link";
    inline constexpr const char* safetyLimiter       = "safety_limiter";

    // 8. Metering
    inline constexpr const char* meterSource         = "meter_source";
    inline constexpr const char* meterMode           = "meter_mode";
}

namespace Solis::SettingIDs
{
    inline constexpr const char* osFactorRt          = "os_factor_rt";
    inline constexpr const char* osFactorOffline     = "os_factor_offline";
    inline constexpr const char* osFilterType        = "os_filter_type";
    inline constexpr const char* osMaxQuality        = "os_max_quality";
    inline constexpr const char* solverMode          = "solver_mode";
    inline constexpr const char* uiScale             = "ui_scale";
    inline constexpr const char* circuitDrawerOpen   = "circuit_drawer_open";
    inline constexpr const char* activePresetName    = "active_preset_name";
    inline constexpr const char* activeABSlot        = "active_ab_slot";
}
