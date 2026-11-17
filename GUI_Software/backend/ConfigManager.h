#pragma once

#include "ChannelConfig.h"

#include <QString>
#include <array>

namespace BIB {

// Owns the LIVE four-channel configuration. PresetManager only stores snapshots.
class ConfigManager {
public:
    explicit ConfigManager(const QString &storageDirectory = {});

    const SystemConfig &active() const { return m_active; }
    const QString &storageDirectory() const { return m_storageDirectory; }

    bool setEqGain(int channel, int band, double gainDb, QString *error = nullptr);
    bool setEqEnabled(int channel, bool enabled, QString *error = nullptr);
    bool setEffectEnabled(int channel, const QString &effect, bool enabled,
                          QString *error = nullptr);
    bool setEffectWetMix(int channel, const QString &effect, double wetMix,
                         QString *error = nullptr);
    bool resetEq(int channel, QString *error = nullptr);

    // These copy snapshots; they never modify entries in the preset library.
    bool applyChannel(int channel, const ChannelConfig &config,
                      const QString &sourcePresetId, QString *error = nullptr);
    bool applyBand(const SystemConfig &config,
                   const QString &sourcePresetId, QString *error = nullptr);

    QString channelPresetId(int channel) const;
    bool channelModified(int channel) const;
    void markChannelPresetRevised(const QString &id);
    void markBandPresetRevised(const QString &id);
    void forgetDeletedChannelPreset(const QString &id);
    void forgetDeletedBandPreset(const QString &id);
    QString bandPresetId() const { return m_bandPresetId; }
    bool bandModified() const { return m_bandModified; }

    bool loadSession(QString *error = nullptr);
    bool saveSession(QString *error = nullptr) const;

private:
    void markEdited(int channel);
    bool validChannelIndex(int channel, QString *error) const;
    EffectConfig *effectConfig(int channel, const QString &effect);

    QString m_storageDirectory;
    SystemConfig m_active;
    std::array<QString, kChannelCount> m_channelPresetIds{};
    std::array<bool, kChannelCount> m_channelModified{};
    QString m_bandPresetId;
    bool m_bandModified = false;
};

} // namespace BIB
