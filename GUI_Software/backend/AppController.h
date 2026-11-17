#pragma once

#include "ConfigManager.h"
#include "PresetManager.h"

#include <array>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

namespace BIB {

// Small public API used by QML. No QML screen reads or writes JSON directly.
class AppController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList channels READ channels NOTIFY configurationChanged)
    Q_PROPERTY(QVariantList eqBandFrequenciesHz READ eqBandFrequenciesHz CONSTANT)
    Q_PROPERTY(QVariantList mixerEffects READ mixerEffects CONSTANT)
    Q_PROPERTY(QVariantList channelPresets READ channelPresets NOTIFY presetsChanged)
    Q_PROPERTY(QVariantList bandPresets READ bandPresets NOTIFY presetsChanged)
    Q_PROPERTY(QString activeBandPresetId READ activeBandPresetId NOTIFY configurationChanged)
    Q_PROPERTY(bool bandModified READ bandModified NOTIFY configurationChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)
    Q_PROPERTY(QString storageDirectory READ storageDirectory CONSTANT)
    // Draft editing isolates changes from the live four-channel configuration.
    Q_PROPERTY(QVariantMap presetDraft READ presetDraft NOTIFY presetDraftChanged)

public:
    explicit AppController(QObject *parent = nullptr);

    QVariantList channels() const;
    QVariantList eqBandFrequenciesHz() const;
    QVariantList mixerEffects() const;
    QVariantList channelPresets() const;
    QVariantList bandPresets() const;
    QString activeBandPresetId() const { return m_config.bandPresetId(); }
    bool bandModified() const { return m_config.bandModified(); }
    QString errorMessage() const { return m_error; }
    QString storageDirectory() const { return m_presets.storageDirectory(); }
    QVariantMap presetDraft() const;

    // All indices are ZERO-BASED: channel 0..3, EQ band 0..5.
    Q_INVOKABLE bool setEqGain(int channel, int band, double gainDb);
    Q_INVOKABLE bool setEqEnabled(int channel, bool enabled);
    Q_INVOKABLE bool resetEq(int channel);
    Q_INVOKABLE bool setEffectEnabled(int channel, const QString &effect,
                                      bool enabled);
    Q_INVOKABLE bool setEffectWetMix(int channel, const QString &effect,
                                     double wetMix);

    Q_INVOKABLE QString saveChannelPreset(int channel, const QString &name);
    Q_INVOKABLE QString saveBandPreset(const QString &name);
    Q_INVOKABLE bool loadChannelPreset(int channel, const QString &id);
    Q_INVOKABLE bool loadBandPreset(const QString &id);
    Q_INVOKABLE bool renameChannelPreset(const QString &id, const QString &name);
    Q_INVOKABLE bool renameBandPreset(const QString &id, const QString &name);
    Q_INVOKABLE bool deleteChannelPreset(const QString &id);
    Q_INVOKABLE bool deleteBandPreset(const QString &id);

    // Edits stay in memory until savePresetEdit(). The live DSP config is untouched.
    Q_INVOKABLE bool beginNewBandPreset(const QString &name);
    Q_INVOKABLE bool copyChannelPresetToBandDraft(int channel, const QString &presetId);
    Q_INVOKABLE bool beginChannelPresetEdit(const QString &id);
    Q_INVOKABLE bool beginBandPresetEdit(const QString &id);
    Q_INVOKABLE bool setDraftName(const QString &name);
    Q_INVOKABLE bool setDraftEqGain(int channel, int band, double gainDb);
    Q_INVOKABLE bool setDraftEqEnabled(int channel, bool enabled);
    Q_INVOKABLE bool resetDraftEq(int channel);
    Q_INVOKABLE bool setDraftEffectEnabled(int channel, const QString &effect, bool enabled);
    Q_INVOKABLE bool setDraftEffectWetMix(int channel, const QString &effect, double wetMix);
    Q_INVOKABLE bool savePresetEdit();
    Q_INVOKABLE void cancelPresetEdit();

signals:
    void configurationChanged();
    void presetsChanged();
    void errorMessageChanged();
    void presetDraftChanged();

private:
    void reportError(const QString &message);
    void clearError();
    bool finishConfigurationChange();
    bool finishPresetChange();
    bool checkChannel(int channel);
    bool checkDraftChannel(int channel);
    EffectConfig *draftEffect(int channel, const QString &effect);

    enum class DraftKind { None, Channel, Band };
    DraftKind m_draftKind = DraftKind::None;
    QString m_draftId;
    QString m_draftName;
    SystemConfig m_draftConfig;
    // Display-only source labels for the current draft; saved presets remain snapshots.
    std::array<QString, kChannelCount> m_draftSources{};

    PresetManager m_presets;
    ConfigManager m_config;
    QString m_error;
};

} // namespace BIB
