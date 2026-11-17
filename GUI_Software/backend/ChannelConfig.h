#pragma once

#include <QString>
#include <array>

namespace BIB {

constexpr int kChannelCount = 4;
constexpr int kEqBandCount = 6;
// Fixed centre frequencies for the 6-band EQ. Actual filter bandwidths
// and coefficient implementation will be defined by the SHARC firmware.
inline constexpr std::array<int, kEqBandCount> kEqCentersHz{{60, 150, 400, 1000, 3000, 10000}};
constexpr double kMinEqGainDb = -12.0;
constexpr double kMaxEqGainDb = 12.0;

// Generic placeholders until the selected SHARC effect algorithms are finalized.
// wetMix is normalized (0.0-1.0); parameter1/2 have no DSP-specific units yet.
struct EffectConfig {
    bool enabled = false;
    double wetMix = 0.0;
    double parameter1 = 0.0;
    double parameter2 = 0.0;
};

// No physical hardware gain/volume is stored here.
struct ChannelConfig {
    std::array<double, kEqBandCount> eqGainDb{};
    bool eqEnabled = true;

    EffectConfig reverb;
    EffectConfig chorus;
    EffectConfig delay;
};

struct SystemConfig {
    std::array<ChannelConfig, kChannelCount> channels{};
};

struct ChannelPreset {
    QString id;       // Stable internal key, independent of display name.
    QString name;
    ChannelConfig config;
};

struct BandPreset {
    QString id;
    QString name;
    SystemConfig config;  // Snapshot of all four channels.
};

} // namespace BIB
