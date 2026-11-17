#pragma once

#include "ChannelConfig.h"

#include <QHash>
#include <QString>
#include <QStringList>

namespace BIB {

// Manages reusable saved presets only. A future ConfigManager will own live
// active channel state and automatic session persistence.
class PresetManager {
public:
    // Empty directory selects Qt's writable application-data directory.
    explicit PresetManager(const QString &storageDirectory = QString());

    // Missing files mean an empty preset library; malformed files are errors.
    // load() does not modify the current library unless both files are valid.
    bool load(QString *error = nullptr);
    bool save(QString *error = nullptr) const;

    // Creating or modifying an entry changes memory only: call save() to
    // persist. Empty QString indicates creation failed.
    QString createChannelPreset(const QString &name,
                                const ChannelConfig &config,
                                QString *error = nullptr);
    QString createBandPreset(const QString &name,
                             const SystemConfig &config,
                             QString *error = nullptr);

    bool renameChannelPreset(const QString &id, const QString &newName,
                             QString *error = nullptr);
    bool renameBandPreset(const QString &id, const QString &newName,
                          QString *error = nullptr);
    bool deleteChannelPreset(const QString &id);
    bool deleteBandPreset(const QString &id);

    // Update the SAVED snapshots in place; do not apply them to active audio.
    // Preset IDs remain unchanged. Caller persists with save().
    bool updateChannelPreset(const QString &id, const QString &name,
                             const ChannelConfig &config, QString *error = nullptr);
    bool updateBandPreset(const QString &id, const QString &name,
                          const SystemConfig &config, QString *error = nullptr);

    // A channel preset can be applied to any channel (0..3).
    bool applyChannelPreset(const QString &id, int channelIndex,
                            SystemConfig &active, QString *error = nullptr) const;
    // A band preset replaces all four active channel configurations.
    bool applyBandPreset(const QString &id,
                         SystemConfig &active, QString *error = nullptr) const;

    bool getChannelPreset(const QString &id, ChannelPreset &out) const;
    bool getBandPreset(const QString &id, BandPreset &out) const;
    QStringList channelPresetIds() const;
    QStringList bandPresetIds() const;
    QString storageDirectory() const { return m_storageDirectory; }

private:
    QString m_storageDirectory;
    QHash<QString, ChannelPreset> m_channelPresets;
    QHash<QString, BandPreset> m_bandPresets;
};

} // namespace BIB
