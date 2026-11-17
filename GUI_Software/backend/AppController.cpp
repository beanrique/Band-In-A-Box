#include "AppController.h"

#include <QDebug>
#include <QVariantMap>
#include <cmath>

namespace BIB {
namespace {

QVariantMap effectToMap(const EffectConfig &effect)
{
    return {{"enabled", effect.enabled},
            {"wetMix", effect.wetMix},
            {"parameter1", effect.parameter1},
            {"parameter2", effect.parameter2}};
}

QVariantMap channelToMap(const ChannelConfig &config)
{
    QVariantList gains;
    for (double gain : config.eqGainDb) gains.append(gain);
    return {{"eqGainsDb", gains},
            {"eqEnabled", config.eqEnabled},
            {"reverb", effectToMap(config.reverb)},
            {"chorus", effectToMap(config.chorus)},
            {"delay", effectToMap(config.delay)}};
}

QVariantList channelsToList(const SystemConfig &config)
{
    QVariantList result;
    for (const auto &channel : config.channels)
        result.append(channelToMap(channel));
    return result;
}

} // namespace

AppController::AppController(QObject *parent)
    : QObject(parent), m_presets(), m_config(m_presets.storageDirectory())
{
    QString error;
    if (!m_presets.load(&error)) reportError("Preset library: " + error);
    if (!m_config.loadSession(&error)) reportError("Active session: " + error);
    qInfo().noquote() << "[BACKEND] Data directory:" << storageDirectory();
    qInfo() << "[BACKEND] Four channel configurations initialized";
    qInfo() << "[DSP] NOT CONNECTED; commands are logged, not transmitted";
}

void AppController::reportError(const QString &message)
{
    qWarning().noquote() << "[BACKEND]" << message;
    if (m_error != message) {
        m_error = message;
        emit errorMessageChanged();
    }
}

void AppController::clearError()
{
    if (!m_error.isEmpty()) {
        m_error.clear();
        emit errorMessageChanged();
    }
}

bool AppController::checkChannel(int channel)
{
    if (channel < 0 || channel >= kChannelCount) {
        reportError("Channel index must be between 0 and 3");
        return false;
    }
    return true;
}

bool AppController::finishConfigurationChange()
{
    emit configurationChanged();
    QString error;
    if (!m_config.saveSession(&error)) {
        reportError(error);
        return false; // In-memory change succeeded, disk persistence failed.
    }
    clearError();
    return true;
}

bool AppController::finishPresetChange()
{
    emit presetsChanged();
    QString error;
    if (!m_presets.save(&error)) {
        reportError(error);
        return false; // In-memory change succeeded, disk persistence failed.
    }
    clearError();
    return true;
}

QVariantList AppController::channels() const
{
    QVariantList result;
    for (int i = 0; i < kChannelCount; ++i) {
        const ChannelConfig &config = m_config.active().channels[i];
        QVariantMap channel = channelToMap(config);
        channel.insert("index", i);
        channel.insert("name", QString("Channel %1").arg(i + 1));
        channel.insert("sourcePresetId", m_config.channelPresetId(i));
        channel.insert("modified", m_config.channelModified(i));
        result.append(channel);
    }
    return result;
}

QVariantMap AppController::presetDraft() const
{
    if (m_draftKind == DraftKind::None) return {};
    QVariantList channelList;
    const int count = m_draftKind == DraftKind::Channel ? 1 : kChannelCount;
    QVariantList sources;
    for (int i = 0; i < count; ++i) {
        channelList.append(channelToMap(m_draftConfig.channels[i]));
        sources.append(m_draftSources[i]);
    }
    return {{"kind", m_draftKind == DraftKind::Channel ? "channel" : "band"},
            {"id", m_draftId}, {"name", m_draftName},
            {"channels", channelList}, {"sources", sources},
            {"isNew", m_draftId.isEmpty()}};
}

QVariantList AppController::eqBandFrequenciesHz() const
{
    QVariantList result;
    for (int centerHz : kEqCentersHz) result.append(centerHz);
    return result;
}

QVariantList AppController::mixerEffects() const
{
    // Metadata drives the MixerPage repeater. Add new effect definitions here
    // once ChannelConfig, JSON persistence, and ConfigManager support them.
    // Key must match both the channel map and setEffectEnabled/WetMix names.
    QVariantList definitions;
    definitions.append(QVariantMap{{"key", "reverb"}, {"label", "REVERB"},
                                   {"controlLabel", "Wet mix"}});
    definitions.append(QVariantMap{{"key", "chorus"}, {"label", "CHORUS"},
                                   {"controlLabel", "Wet mix"}});
    definitions.append(QVariantMap{{"key", "delay"}, {"label", "DELAY"},
                                   {"controlLabel", "Wet mix"}});
    return definitions;
}

QVariantList AppController::channelPresets() const
{
    QVariantList result;
    for (const QString &id : m_presets.channelPresetIds()) {
        ChannelPreset preset;
        if (m_presets.getChannelPreset(id, preset))
            result.append(QVariantMap{{"id", preset.id}, {"name", preset.name},
                                      {"config", channelToMap(preset.config)}});
    }
    return result;
}

QVariantList AppController::bandPresets() const
{
    QVariantList result;
    for (const QString &id : m_presets.bandPresetIds()) {
        BandPreset preset;
        if (m_presets.getBandPreset(id, preset))
            result.append(QVariantMap{{"id", preset.id}, {"name", preset.name},
                                      {"channels", channelsToList(preset.config)}});
    }
    return result;
}

bool AppController::setEqGain(int channel, int band, double gainDb)
{
    QString error;
    if (!m_config.setEqGain(channel, band, gainDb, &error)) {
        reportError(error);
        return false;
    }
    qInfo() << "[DSP COMMAND PREVIEW] SET_EQ channel=" << channel + 1
            << "band=" << band + 1 << "centerHz=" << kEqCentersHz[band]
            << "gainDb=" << gainDb;
    return finishConfigurationChange();
}

bool AppController::setEqEnabled(int channel, bool enabled)
{
    QString error;
    if (!m_config.setEqEnabled(channel, enabled, &error)) {
        reportError(error);
        return false;
    }
    qInfo() << "[DSP COMMAND PREVIEW] EQ_BYPASS channel=" << channel + 1
            << "enabled=" << enabled;
    return finishConfigurationChange();
}

bool AppController::resetEq(int channel)
{
    QString error;
    if (!m_config.resetEq(channel, &error)) {
        reportError(error);
        return false;
    }
    qInfo() << "[DSP COMMAND PREVIEW] RESET_EQ channel=" << channel + 1;
    return finishConfigurationChange();
}

bool AppController::setEffectEnabled(int channel, const QString &effect, bool enabled)
{
    QString error;
    if (!m_config.setEffectEnabled(channel, effect, enabled, &error)) {
        reportError(error);
        return false;
    }
    qInfo() << "[DSP COMMAND PREVIEW] EFFECT_ENABLE channel=" << channel + 1
            << "effect=" << effect << "enabled=" << enabled;
    return finishConfigurationChange();
}

bool AppController::setEffectWetMix(int channel, const QString &effect, double wetMix)
{
    QString error;
    if (!m_config.setEffectWetMix(channel, effect, wetMix, &error)) {
        reportError(error);
        return false;
    }
    qInfo() << "[DSP COMMAND PREVIEW] EFFECT_WET channel=" << channel + 1
            << "effect=" << effect << "wetMix=" << wetMix;
    return finishConfigurationChange();
}

QString AppController::saveChannelPreset(int channel, const QString &name)
{
    if (!checkChannel(channel)) return {};
    QString error;
    const QString id = m_presets.createChannelPreset(
        name, m_config.active().channels[channel], &error);
    if (id.isEmpty()) {
        reportError(error);
        return {};
    }
    if (!finishPresetChange()) return {};
    qInfo() << "[PRESET] Saved channel preset" << id << name;
    return id;
}

QString AppController::saveBandPreset(const QString &name)
{
    QString error;
    const QString id = m_presets.createBandPreset(name, m_config.active(), &error);
    if (id.isEmpty()) {
        reportError(error);
        return {};
    }
    if (!finishPresetChange()) return {};
    qInfo() << "[PRESET] Saved band preset" << id << name;
    return id;
}

bool AppController::loadChannelPreset(int channel, const QString &id)
{
    if (!checkChannel(channel)) return false;
    ChannelPreset preset;
    if (!m_presets.getChannelPreset(id, preset)) {
        reportError("Channel preset not found: " + id);
        return false;
    }
    QString error;
    if (!m_config.applyChannel(channel, preset.config, id, &error)) {
        reportError(error);
        return false;
    }
    qInfo() << "[DSP COMMAND PREVIEW] APPLY_CHANNEL_PRESET channel=" << channel + 1
            << "preset=" << id;
    return finishConfigurationChange();
}

bool AppController::loadBandPreset(const QString &id)
{
    BandPreset preset;
    if (!m_presets.getBandPreset(id, preset)) {
        reportError("Band preset not found: " + id);
        return false;
    }
    QString error;
    if (!m_config.applyBand(preset.config, id, &error)) {
        reportError(error);
        return false;
    }
    qInfo() << "[DSP COMMAND PREVIEW] APPLY_BAND_PRESET preset=" << id;
    return finishConfigurationChange();
}

bool AppController::renameChannelPreset(const QString &id, const QString &name)
{
    QString error;
    if (!m_presets.renameChannelPreset(id, name, &error)) {
        reportError(error);
        return false;
    }
    return finishPresetChange();
}

bool AppController::renameBandPreset(const QString &id, const QString &name)
{
    QString error;
    if (!m_presets.renameBandPreset(id, name, &error)) {
        reportError(error);
        return false;
    }
    return finishPresetChange();
}

bool AppController::deleteChannelPreset(const QString &id)
{
    if (!m_presets.deleteChannelPreset(id)) {
        reportError("Channel preset not found: " + id);
        return false;
    }
    if (!finishPresetChange()) return false;
    // Removing a saved preset must not disturb the live audio configuration.
    m_config.forgetDeletedChannelPreset(id);
    emit configurationChanged();
    QString error;
    if (!m_config.saveSession(&error))
        reportError("Preset deleted, but session metadata could not be saved: " + error);
    qInfo() << "[PRESET] Deleted channel preset" << id;
    return true;
}

bool AppController::deleteBandPreset(const QString &id)
{
    if (!m_presets.deleteBandPreset(id)) {
        reportError("Band preset not found: " + id);
        return false;
    }
    if (!finishPresetChange()) return false;
    m_config.forgetDeletedBandPreset(id);
    emit configurationChanged();
    QString error;
    if (!m_config.saveSession(&error))
        reportError("Preset deleted, but session metadata could not be saved: " + error);
    qInfo() << "[PRESET] Deleted band preset" << id;
    return true;
}

bool AppController::beginNewBandPreset(const QString &name)
{
    // No library entry is created until Save. Cancel safely discards this draft.
    m_draftKind = DraftKind::Band;
    m_draftId.clear();
    m_draftName = name.trimmed();
    m_draftConfig = m_config.active();
    m_draftSources.fill("Current active channel");
    clearError();
    emit presetDraftChanged();
    return true;
}

bool AppController::copyChannelPresetToBandDraft(int channel, const QString &presetId)
{
    if (m_draftKind != DraftKind::Band || !checkDraftChannel(channel)) {
        reportError("Open a band preset before copying channel presets");
        return false;
    }
    ChannelPreset preset;
    if (!m_presets.getChannelPreset(presetId, preset)) {
        reportError("Channel preset not found: " + presetId);
        return false;
    }
    // COPY the complete channel settings. There is no dependency/link to the
    // source preset, so later rename/delete cannot alter this band snapshot.
    m_draftConfig.channels[channel] = preset.config;
    m_draftSources[channel] = "Copied: " + preset.name;
    clearError();
    emit presetDraftChanged();
    return true;
}

bool AppController::beginChannelPresetEdit(const QString &id)
{
    ChannelPreset preset;
    if (!m_presets.getChannelPreset(id, preset)) {
        reportError("Channel preset not found: " + id);
        return false;
    }
    m_draftKind = DraftKind::Channel;
    m_draftId = preset.id;
    m_draftName = preset.name;
    m_draftConfig = SystemConfig{};
    m_draftConfig.channels[0] = preset.config;
    m_draftSources.fill(QString{});
    clearError();
    emit presetDraftChanged();
    return true;
}

bool AppController::beginBandPresetEdit(const QString &id)
{
    BandPreset preset;
    if (!m_presets.getBandPreset(id, preset)) {
        reportError("Band preset not found: " + id);
        return false;
    }
    m_draftKind = DraftKind::Band;
    m_draftId = preset.id;
    m_draftName = preset.name;
    m_draftConfig = preset.config;
    m_draftSources.fill("Saved band snapshot");
    clearError();
    emit presetDraftChanged();
    return true;
}

bool AppController::checkDraftChannel(int channel)
{
    if (m_draftKind == DraftKind::None) {
        reportError("No preset is currently open for editing");
        return false;
    }
    const int size = m_draftKind == DraftKind::Channel ? 1 : kChannelCount;
    if (channel < 0 || channel >= size) {
        reportError("Invalid preset channel index");
        return false;
    }
    return true;
}

EffectConfig *AppController::draftEffect(int channel, const QString &effect)
{
    auto &config = m_draftConfig.channels[channel];
    if (effect.compare("reverb", Qt::CaseInsensitive) == 0) return &config.reverb;
    if (effect.compare("chorus", Qt::CaseInsensitive) == 0) return &config.chorus;
    if (effect.compare("delay", Qt::CaseInsensitive) == 0) return &config.delay;
    return nullptr;
}

bool AppController::setDraftName(const QString &name)
{
    if (m_draftKind == DraftKind::None) {
        reportError("No preset is open for editing");
        return false;
    }
    m_draftName = name;
    emit presetDraftChanged();
    return true; // Name uniqueness/length checked when saved.
}

bool AppController::setDraftEqGain(int channel, int band, double gainDb)
{
    if (!checkDraftChannel(channel)) return false;
    if (band < 0 || band >= kEqBandCount || !std::isfinite(gainDb) ||
        gainDb < kMinEqGainDb || gainDb > kMaxEqGainDb) {
        reportError("EQ band must be 1-6 and gain between -12 and +12 dB");
        return false;
    }
    m_draftConfig.channels[channel].eqGainDb[band] = gainDb;
    clearError();
    emit presetDraftChanged();
    return true;
}

bool AppController::setDraftEqEnabled(int channel, bool enabled)
{
    if (!checkDraftChannel(channel)) return false;
    m_draftConfig.channels[channel].eqEnabled = enabled;
    clearError();
    emit presetDraftChanged();
    return true;
}

bool AppController::resetDraftEq(int channel)
{
    if (!checkDraftChannel(channel)) return false;
    m_draftConfig.channels[channel].eqGainDb.fill(0.0);
    clearError();
    emit presetDraftChanged();
    return true;
}

bool AppController::setDraftEffectEnabled(int channel, const QString &effect, bool enabled)
{
    if (!checkDraftChannel(channel)) return false;
    EffectConfig *fx = draftEffect(channel, effect);
    if (!fx) {
        reportError("Unknown effect: " + effect);
        return false;
    }
    fx->enabled = enabled;
    clearError();
    emit presetDraftChanged();
    return true;
}

bool AppController::setDraftEffectWetMix(int channel, const QString &effect, double wetMix)
{
    if (!checkDraftChannel(channel)) return false;
    if (!std::isfinite(wetMix) || wetMix < 0.0 || wetMix > 1.0) {
        reportError("Wet mix must be between 0 and 1");
        return false;
    }
    EffectConfig *fx = draftEffect(channel, effect);
    if (!fx) {
        reportError("Unknown effect: " + effect);
        return false;
    }
    fx->wetMix = wetMix;
    clearError();
    emit presetDraftChanged();
    return true;
}

bool AppController::savePresetEdit()
{
    if (m_draftKind == DraftKind::None) {
        reportError("No preset is open for editing");
        return false;
    }
    QString error;
    bool ok = false;
    const bool creating = m_draftId.isEmpty();
    if (m_draftKind == DraftKind::Channel) {
        ok = m_presets.updateChannelPreset(m_draftId, m_draftName,
                                            m_draftConfig.channels[0], &error);
    } else if (creating) {
        const QString newId = m_presets.createBandPreset(m_draftName,
                                                          m_draftConfig, &error);
        ok = !newId.isEmpty();
        if (ok) m_draftId = newId;
    } else {
        ok = m_presets.updateBandPreset(m_draftId, m_draftName,
                                         m_draftConfig, &error);
    }
    if (!ok) {
        reportError(error);
        return false;
    }
    if (!finishPresetChange()) return false;

    // Only revisions to existing saved presets need to mark loaded sources modified.
    // Creating a new band preset must not change live settings or source flags.
    if (!creating) {
        if (m_draftKind == DraftKind::Channel)
            m_config.markChannelPresetRevised(m_draftId);
        else
            m_config.markBandPresetRevised(m_draftId);
        emit configurationChanged();
        if (!m_config.saveSession(&error))
            reportError("Preset saved, but active session status could not be saved: " + error);
    }
    qInfo() << "[PRESET]" << (creating ? "Created" : "Updated")
            << "saved snapshot; no DSP command sent:" << m_draftId;
    cancelPresetEdit();
    return true;
}

void AppController::cancelPresetEdit()
{
    m_draftKind = DraftKind::None;
    m_draftId.clear();
    m_draftName.clear();
    m_draftConfig = SystemConfig{};
    m_draftSources.fill(QString{});
    clearError();
    emit presetDraftChanged();
}

} // namespace BIB
