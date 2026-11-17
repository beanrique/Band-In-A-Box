#include "ConfigManager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStandardPaths>

#include <cmath>

namespace BIB {
namespace {

constexpr int kSessionSchemaVersion = 1;

bool fail(QString *error, const QString &message)
{
    if (error) *error = message;
    return false;
}

bool finiteNumber(const QJsonValue &input, double &output)
{
    if (!input.isDouble()) return false;
    output = input.toDouble();
    return std::isfinite(output);
}

bool validEffect(const EffectConfig &fx)
{
    return std::isfinite(fx.wetMix) && fx.wetMix >= 0.0 && fx.wetMix <= 1.0 &&
           std::isfinite(fx.parameter1) && std::isfinite(fx.parameter2);
}

bool validChannel(const ChannelConfig &config)
{
    for (double gain : config.eqGainDb) {
        if (!std::isfinite(gain) || gain < kMinEqGainDb || gain > kMaxEqGainDb)
            return false;
    }
    return validEffect(config.reverb) && validEffect(config.chorus) &&
           validEffect(config.delay);
}

QJsonObject effectToJson(const EffectConfig &fx)
{
    return {{"enabled", fx.enabled},
            {"wetMix", fx.wetMix},
            {"parameter1", fx.parameter1},
            {"parameter2", fx.parameter2}};
}

bool effectFromJson(const QJsonValue &value, EffectConfig &out)
{
    if (!value.isObject()) return false;
    const auto object = value.toObject();
    if (!object.value("enabled").isBool() ||
        !finiteNumber(object.value("wetMix"), out.wetMix) ||
        !finiteNumber(object.value("parameter1"), out.parameter1) ||
        !finiteNumber(object.value("parameter2"), out.parameter2)) return false;
    out.enabled = object.value("enabled").toBool();
    return validEffect(out);
}

QJsonObject channelToJson(const ChannelConfig &config)
{
    QJsonArray gains;
    for (const double gain : config.eqGainDb) gains.append(gain);
    return {{"eq", QJsonObject{{"enabled", config.eqEnabled},
                               {"gainsDb", gains}}},
            {"effects", QJsonObject{{"reverb", effectToJson(config.reverb)},
                                    {"chorus", effectToJson(config.chorus)},
                                    {"delay", effectToJson(config.delay)}}}};
}

bool channelFromJson(const QJsonValue &value, ChannelConfig &config)
{
    if (!value.isObject()) return false;
    const QJsonObject object = value.toObject();
    if (!object.value("eq").isObject() || !object.value("effects").isObject())
        return false;
    const QJsonObject eq = object.value("eq").toObject();
    const QJsonObject effects = object.value("effects").toObject();
    if (!eq.value("enabled").isBool() || !eq.value("gainsDb").isArray())
        return false;
    const QJsonArray gains = eq.value("gainsDb").toArray();
    if (gains.size() != kEqBandCount) return false;
    config.eqEnabled = eq.value("enabled").toBool();
    for (int i = 0; i < kEqBandCount; ++i) {
        if (!finiteNumber(gains.at(i), config.eqGainDb[i])) return false;
    }
    return effectFromJson(effects.value("reverb"), config.reverb) &&
           effectFromJson(effects.value("chorus"), config.chorus) &&
           effectFromJson(effects.value("delay"), config.delay) &&
           validChannel(config);
}

} // namespace

ConfigManager::ConfigManager(const QString &storageDirectory)
    : m_storageDirectory(storageDirectory.isEmpty()
          ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
          : QDir::cleanPath(storageDirectory))
{
}

bool ConfigManager::validChannelIndex(int channel, QString *error) const
{
    if (channel < 0 || channel >= kChannelCount)
        return fail(error, "Channel index must be between 0 and 3");
    return true;
}

EffectConfig *ConfigManager::effectConfig(int channel, const QString &effect)
{
    ChannelConfig &config = m_active.channels[channel];
    if (effect.compare("reverb", Qt::CaseInsensitive) == 0) return &config.reverb;
    if (effect.compare("chorus", Qt::CaseInsensitive) == 0) return &config.chorus;
    if (effect.compare("delay", Qt::CaseInsensitive) == 0) return &config.delay;
    return nullptr;
}

void ConfigManager::markEdited(int channel)
{
    // Preserve the source preset ID, but mark the working copy modified.
    m_channelModified[channel] = true;
    if (!m_bandPresetId.isEmpty()) m_bandModified = true;
}

bool ConfigManager::setEqGain(int channel, int band, double gainDb, QString *error)
{
    if (!validChannelIndex(channel, error)) return false;
    if (band < 0 || band >= kEqBandCount)
        return fail(error, "EQ band index must be between 0 and 5");
    if (!std::isfinite(gainDb) || gainDb < kMinEqGainDb || gainDb > kMaxEqGainDb)
        return fail(error, "EQ gain must be between -12 and +12 dB");
    if (m_active.channels[channel].eqGainDb[band] != gainDb) {
        m_active.channels[channel].eqGainDb[band] = gainDb;
        markEdited(channel);
    }
    if (error) error->clear();
    return true;
}

bool ConfigManager::setEqEnabled(int channel, bool enabled, QString *error)
{
    if (!validChannelIndex(channel, error)) return false;
    if (m_active.channels[channel].eqEnabled != enabled) {
        m_active.channels[channel].eqEnabled = enabled;
        markEdited(channel);
    }
    if (error) error->clear();
    return true;
}

bool ConfigManager::setEffectEnabled(int channel, const QString &effect,
                                     bool enabled, QString *error)
{
    if (!validChannelIndex(channel, error)) return false;
    EffectConfig *fx = effectConfig(channel, effect);
    if (!fx) return fail(error, "Unknown effect: " + effect);
    if (fx->enabled != enabled) {
        fx->enabled = enabled;
        markEdited(channel);
    }
    if (error) error->clear();
    return true;
}

bool ConfigManager::setEffectWetMix(int channel, const QString &effect,
                                    double wetMix, QString *error)
{
    if (!validChannelIndex(channel, error)) return false;
    EffectConfig *fx = effectConfig(channel, effect);
    if (!fx) return fail(error, "Unknown effect: " + effect);
    if (!std::isfinite(wetMix) || wetMix < 0.0 || wetMix > 1.0)
        return fail(error, "Wet mix must be between 0 and 1");
    if (fx->wetMix != wetMix) {
        fx->wetMix = wetMix;
        markEdited(channel);
    }
    if (error) error->clear();
    return true;
}

bool ConfigManager::resetEq(int channel, QString *error)
{
    if (!validChannelIndex(channel, error)) return false;
    bool changed = false;
    for (double &gain : m_active.channels[channel].eqGainDb) {
        if (gain != 0.0) { gain = 0.0; changed = true; }
    }
    if (changed) markEdited(channel);
    if (error) error->clear();
    return true;
}

bool ConfigManager::applyChannel(int channel, const ChannelConfig &config,
                                 const QString &sourcePresetId, QString *error)
{
    if (!validChannelIndex(channel, error)) return false;
    if (!validChannel(config)) return fail(error, "Channel preset is invalid");
    m_active.channels[channel] = config;
    m_channelPresetIds[channel] = sourcePresetId;
    m_channelModified[channel] = false;
    if (!m_bandPresetId.isEmpty()) m_bandModified = true;
    if (error) error->clear();
    return true;
}

bool ConfigManager::applyBand(const SystemConfig &config,
                              const QString &sourcePresetId, QString *error)
{
    for (const ChannelConfig &channel : config.channels)
        if (!validChannel(channel)) return fail(error, "Band preset is invalid");
    m_active = config;
    m_channelPresetIds = {};
    m_channelModified = {};
    m_bandPresetId = sourcePresetId;
    m_bandModified = false;
    if (error) error->clear();
    return true;
}

QString ConfigManager::channelPresetId(int channel) const
{
    return channel >= 0 && channel < kChannelCount ? m_channelPresetIds[channel] : QString{};
}

bool ConfigManager::channelModified(int channel) const
{
    return channel >= 0 && channel < kChannelCount && m_channelModified[channel];
}

void ConfigManager::markChannelPresetRevised(const QString &id)
{
    for (int i = 0; i < kChannelCount; ++i)
        if (!id.isEmpty() && m_channelPresetIds[i] == id)
            m_channelModified[i] = true;
}

void ConfigManager::markBandPresetRevised(const QString &id)
{
    if (!id.isEmpty() && m_bandPresetId == id)
        m_bandModified = true;
}

void ConfigManager::forgetDeletedChannelPreset(const QString &id)
{
    if (id.isEmpty()) return;
    for (int i = 0; i < kChannelCount; ++i) {
        if (m_channelPresetIds[i] == id) {
            m_channelPresetIds[i].clear();
            m_channelModified[i] = true;
        }
    }
}

void ConfigManager::forgetDeletedBandPreset(const QString &id)
{
    if (!id.isEmpty() && m_bandPresetId == id) {
        m_bandPresetId.clear();
        m_bandModified = true;
    }
}

bool ConfigManager::loadSession(QString *error)
{
    const QString path = QDir(m_storageDirectory).filePath("active_session.json");
    if (!QFileInfo::exists(path)) {
        if (error) error->clear();
        return true; // Initial install: keep four default channels.
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return fail(error, "Cannot open active session: " + file.errorString());
    QJsonParseError jsonError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &jsonError);
    if (jsonError.error != QJsonParseError::NoError || !document.isObject())
        return fail(error, "Invalid active session JSON: " + jsonError.errorString());
    const QJsonObject root = document.object();
    if (root.value("schemaVersion").toInt(-1) != kSessionSchemaVersion ||
        !root.value("channels").isArray())
        return fail(error, "Unsupported active session format");
    const QJsonArray entries = root.value("channels").toArray();
    if (entries.size() != kChannelCount)
        return fail(error, "Active session must contain four channels");

    SystemConfig restored;
    std::array<QString, kChannelCount> presetIds{};
    std::array<bool, kChannelCount> modified{};
    for (int i = 0; i < kChannelCount; ++i) {
        if (!entries.at(i).isObject()) return fail(error, "Invalid channel entry");
        const QJsonObject entry = entries.at(i).toObject();
        if (!channelFromJson(entry.value("config"), restored.channels[i]))
            return fail(error, "Invalid settings in active channel " + QString::number(i + 1));
        if (!entry.value("sourcePresetId").isString() || !entry.value("modified").isBool())
            return fail(error, "Invalid preset metadata in active session");
        presetIds[i] = entry.value("sourcePresetId").toString();
        modified[i] = entry.value("modified").toBool();
    }
    if (!root.value("bandPresetId").isString() || !root.value("bandModified").isBool())
        return fail(error, "Invalid band preset metadata");

    // Replace live state only after all four channels have been validated.
    m_active = restored;
    m_channelPresetIds = presetIds;
    m_channelModified = modified;
    m_bandPresetId = root.value("bandPresetId").toString();
    m_bandModified = root.value("bandModified").toBool();
    if (error) error->clear();
    return true;
}

bool ConfigManager::saveSession(QString *error) const
{
    if (!QDir().mkpath(m_storageDirectory))
        return fail(error, "Cannot create session directory: " + m_storageDirectory);
    QJsonArray entries;
    for (int i = 0; i < kChannelCount; ++i) {
        entries.append(QJsonObject{{"config", channelToJson(m_active.channels[i])},
                                   {"sourcePresetId", m_channelPresetIds[i]},
                                   {"modified", m_channelModified[i]}});
    }
    const QJsonObject root{{"schemaVersion", kSessionSchemaVersion},
                           {"channels", entries},
                           {"bandPresetId", m_bandPresetId},
                           {"bandModified", m_bandModified}};
    const QString path = QDir(m_storageDirectory).filePath("active_session.json");
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return fail(error, "Cannot save session: " + file.errorString());
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) {
        file.cancelWriting();
        return fail(error, "Cannot write session: " + file.errorString());
    }
    if (!file.commit())
        return fail(error, "Cannot commit session: " + file.errorString());
    if (error) error->clear();
    return true;
}

} // namespace BIB
