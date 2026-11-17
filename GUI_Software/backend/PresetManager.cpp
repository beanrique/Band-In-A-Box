#include "PresetManager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

#include <cmath>
#include <utility>

namespace BIB {
namespace {

constexpr int kSchemaVersion = 1;
constexpr int kMaxPresetNameLength = 32;

bool fail(QString *error, const QString &message)
{
    if (error) *error = message;
    return false;
}

bool validName(const QString &name)
{
    const QString cleaned = name.trimmed();
    if (cleaned.isEmpty() || cleaned.size() > kMaxPresetNameLength) return false;
    for (const QChar c : cleaned) {
        if (!c.isPrint()) return false;
    }
    return true;
}

template <typename Preset>
bool nameTaken(const QHash<QString, Preset> &presets,
               const QString &name, const QString &exceptId = {})
{
    for (auto it = presets.cbegin(); it != presets.cend(); ++it) {
        if (it.key() != exceptId &&
            it.value().name.compare(name, Qt::CaseInsensitive) == 0)
            return true;
    }
    return false;
}

bool finiteNumber(const QJsonValue &value, double &number)
{
    if (!value.isDouble()) return false;
    number = value.toDouble();
    return std::isfinite(number);
}

bool validEffect(const EffectConfig &fx)
{
    return std::isfinite(fx.wetMix) && fx.wetMix >= 0.0 && fx.wetMix <= 1.0 &&
           std::isfinite(fx.parameter1) && std::isfinite(fx.parameter2);
}

bool validChannel(const ChannelConfig &channel)
{
    for (double gain : channel.eqGainDb) {
        if (!std::isfinite(gain) || gain < kMinEqGainDb || gain > kMaxEqGainDb)
            return false;
    }
    return validEffect(channel.reverb) && validEffect(channel.chorus) &&
           validEffect(channel.delay);
}

bool validSystem(const SystemConfig &system)
{
    for (const ChannelConfig &channel : system.channels) {
        if (!validChannel(channel)) return false;
    }
    return true;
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
    const QJsonObject obj = value.toObject();
    if (!obj.value("enabled").isBool() ||
        !finiteNumber(obj.value("wetMix"), out.wetMix) ||
        !finiteNumber(obj.value("parameter1"), out.parameter1) ||
        !finiteNumber(obj.value("parameter2"), out.parameter2)) return false;
    out.enabled = obj.value("enabled").toBool();
    return validEffect(out);
}

QJsonObject channelToJson(const ChannelConfig &channel)
{
    QJsonArray gains;
    for (double gain : channel.eqGainDb) gains.append(gain);
    return {{"eq", QJsonObject{{"enabled", channel.eqEnabled}, {"gainsDb", gains}}},
            {"effects", QJsonObject{{"reverb", effectToJson(channel.reverb)},
                                    {"chorus", effectToJson(channel.chorus)},
                                    {"delay", effectToJson(channel.delay)}}}};
}

bool channelFromJson(const QJsonValue &value, ChannelConfig &out)
{
    if (!value.isObject()) return false;
    const QJsonObject obj = value.toObject();
    if (!obj.value("eq").isObject() || !obj.value("effects").isObject()) return false;
    const QJsonObject eq = obj.value("eq").toObject();
    const QJsonObject effects = obj.value("effects").toObject();
    if (!eq.value("enabled").isBool() || !eq.value("gainsDb").isArray()) return false;
    const QJsonArray gains = eq.value("gainsDb").toArray();
    if (gains.size() != kEqBandCount) return false;

    out.eqEnabled = eq.value("enabled").toBool();
    for (int i = 0; i < kEqBandCount; ++i) {
        if (!finiteNumber(gains.at(i), out.eqGainDb[i])) return false;
    }
    if (!effectFromJson(effects.value("reverb"), out.reverb) ||
        !effectFromJson(effects.value("chorus"), out.chorus) ||
        !effectFromJson(effects.value("delay"), out.delay)) return false;
    return validChannel(out);
}

QJsonObject systemToJson(const SystemConfig &config)
{
    QJsonArray channels;
    for (const ChannelConfig &channel : config.channels)
        channels.append(channelToJson(channel));
    return {{"channels", channels}};
}

bool systemFromJson(const QJsonValue &value, SystemConfig &out)
{
    if (!value.isObject()) return false;
    const QJsonValue arrayValue = value.toObject().value("channels");
    if (!arrayValue.isArray()) return false;
    const QJsonArray channels = arrayValue.toArray();
    if (channels.size() != kChannelCount) return false;
    for (int i = 0; i < kChannelCount; ++i) {
        if (!channelFromJson(channels.at(i), out.channels[i])) return false;
    }
    return true;
}

bool readJsonRoot(const QString &path, QJsonObject &root, QString *error)
{
    if (!QFileInfo::exists(path)) {
        root = {{"schemaVersion", kSchemaVersion}, {"presets", QJsonArray{}}};
        return true;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return fail(error, "Cannot open " + path + ": " + file.errorString());
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject())
        return fail(error, "Invalid JSON in " + path + ": " + parseError.errorString());
    root = doc.object();
    if (root.value("schemaVersion").toInt(-1) != kSchemaVersion ||
        !root.value("presets").isArray())
        return fail(error, "Unsupported schema or missing presets array in " + path);
    return true;
}

bool writeJsonRoot(const QString &path, const QJsonObject &root, QString *error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return fail(error, "Cannot save " + path + ": " + file.errorString());
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) {
        file.cancelWriting();
        return fail(error, "Failed to write " + path + ": " + file.errorString());
    }
    if (!file.commit())
        return fail(error, "Failed to commit " + path + ": " + file.errorString());
    return true;
}

QString newId(const QString &prefix)
{
    return prefix + QUuid::createUuid().toString(QUuid::WithoutBraces);
}

} // namespace

PresetManager::PresetManager(const QString &storageDirectory)
    : m_storageDirectory(storageDirectory.isEmpty()
          ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
          : QDir::cleanPath(storageDirectory))
{
}

bool PresetManager::load(QString *error)
{
    QJsonObject channelRoot, bandRoot;
    if (!readJsonRoot(QDir(m_storageDirectory).filePath("channel_presets.json"),
                      channelRoot, error) ||
        !readJsonRoot(QDir(m_storageDirectory).filePath("band_presets.json"),
                      bandRoot, error)) return false;

    QHash<QString, ChannelPreset> channels;
    QHash<QString, BandPreset> bands;

    for (const QJsonValue &entry : channelRoot.value("presets").toArray()) {
        if (!entry.isObject()) return fail(error, "Malformed channel preset entry");
        const QJsonObject obj = entry.toObject();
        ChannelPreset preset;
        if (!obj.value("id").isString() || !obj.value("name").isString())
            return fail(error, "Missing channel preset ID or name");
        preset.id = obj.value("id").toString();
        preset.name = obj.value("name").toString();
        if (!preset.id.startsWith("CP-") || !validName(preset.name) ||
            channels.contains(preset.id) || nameTaken(channels, preset.name) ||
            !channelFromJson(obj.value("config"), preset.config))
            return fail(error, "Invalid or duplicate channel preset: " + preset.id);
        channels.insert(preset.id, preset);
    }

    for (const QJsonValue &entry : bandRoot.value("presets").toArray()) {
        if (!entry.isObject()) return fail(error, "Malformed band preset entry");
        const QJsonObject obj = entry.toObject();
        BandPreset preset;
        if (!obj.value("id").isString() || !obj.value("name").isString())
            return fail(error, "Missing band preset ID or name");
        preset.id = obj.value("id").toString();
        preset.name = obj.value("name").toString();
        if (!preset.id.startsWith("BP-") || !validName(preset.name) ||
            bands.contains(preset.id) || nameTaken(bands, preset.name) ||
            !systemFromJson(obj.value("config"), preset.config))
            return fail(error, "Invalid or duplicate band preset: " + preset.id);
        bands.insert(preset.id, preset);
    }

    // Only replace existing in-memory data after both libraries pass validation.
    m_channelPresets = std::move(channels);
    m_bandPresets = std::move(bands);
    if (error) error->clear();
    return true;
}

bool PresetManager::save(QString *error) const
{
    if (!QDir().mkpath(m_storageDirectory))
        return fail(error, "Cannot create preset directory: " + m_storageDirectory);

    QJsonArray channels;
    for (const ChannelPreset &p : m_channelPresets)
        channels.append(QJsonObject{{"id", p.id}, {"name", p.name},
                                    {"config", channelToJson(p.config)}});
    QJsonArray bands;
    for (const BandPreset &p : m_bandPresets)
        bands.append(QJsonObject{{"id", p.id}, {"name", p.name},
                                 {"config", systemToJson(p.config)}});

    const QJsonObject channelRoot{{"schemaVersion", kSchemaVersion}, {"presets", channels}};
    const QJsonObject bandRoot{{"schemaVersion", kSchemaVersion}, {"presets", bands}};
    if (!writeJsonRoot(QDir(m_storageDirectory).filePath("channel_presets.json"),
                       channelRoot, error) ||
        !writeJsonRoot(QDir(m_storageDirectory).filePath("band_presets.json"),
                       bandRoot, error)) return false;
    if (error) error->clear();
    return true;
}

QString PresetManager::createChannelPreset(const QString &name,
                                           const ChannelConfig &config,
                                           QString *error)
{
    const QString cleanName = name.trimmed();
    if (!validName(cleanName)) {
        fail(error, "Channel preset name must be 1-32 printable characters");
        return {};
    }
    if (nameTaken(m_channelPresets, cleanName)) {
        fail(error, "A channel preset with this name already exists");
        return {};
    }
    if (!validChannel(config)) {
        fail(error, "Channel preset contains an out-of-range setting");
        return {};
    }
    const QString id = newId("CP-");
    m_channelPresets.insert(id, ChannelPreset{id, cleanName, config});
    if (error) error->clear();
    return id;
}

QString PresetManager::createBandPreset(const QString &name,
                                        const SystemConfig &config,
                                        QString *error)
{
    const QString cleanName = name.trimmed();
    if (!validName(cleanName)) {
        fail(error, "Band preset name must be 1-32 printable characters");
        return {};
    }
    if (nameTaken(m_bandPresets, cleanName)) {
        fail(error, "A band preset with this name already exists");
        return {};
    }
    if (!validSystem(config)) {
        fail(error, "Band preset contains an out-of-range setting");
        return {};
    }
    const QString id = newId("BP-");
    m_bandPresets.insert(id, BandPreset{id, cleanName, config});
    if (error) error->clear();
    return id;
}

bool PresetManager::renameChannelPreset(const QString &id,
                                         const QString &newName, QString *error)
{
    auto it = m_channelPresets.find(id);
    if (it == m_channelPresets.end())
        return fail(error, "Channel preset not found: " + id);
    const QString cleanName = newName.trimmed();
    if (!validName(cleanName) || nameTaken(m_channelPresets, cleanName, id))
        return fail(error, "Invalid or duplicate channel preset name");
    it.value().name = cleanName;
    if (error) error->clear();
    return true;
}

bool PresetManager::renameBandPreset(const QString &id,
                                      const QString &newName, QString *error)
{
    auto it = m_bandPresets.find(id);
    if (it == m_bandPresets.end())
        return fail(error, "Band preset not found: " + id);
    const QString cleanName = newName.trimmed();
    if (!validName(cleanName) || nameTaken(m_bandPresets, cleanName, id))
        return fail(error, "Invalid or duplicate band preset name");
    it.value().name = cleanName;
    if (error) error->clear();
    return true;
}

bool PresetManager::updateChannelPreset(const QString &id, const QString &name,
                                        const ChannelConfig &config, QString *error)
{
    auto it = m_channelPresets.find(id);
    if (it == m_channelPresets.end())
        return fail(error, "Channel preset not found: " + id);
    const QString cleanName = name.trimmed();
    if (!validName(cleanName) || nameTaken(m_channelPresets, cleanName, id))
        return fail(error, "Invalid or duplicate channel preset name");
    if (!validChannel(config))
        return fail(error, "Channel preset has out-of-range settings");
    it.value().name = cleanName;
    it.value().config = config;
    if (error) error->clear();
    return true;
}

bool PresetManager::updateBandPreset(const QString &id, const QString &name,
                                     const SystemConfig &config, QString *error)
{
    auto it = m_bandPresets.find(id);
    if (it == m_bandPresets.end())
        return fail(error, "Band preset not found: " + id);
    const QString cleanName = name.trimmed();
    if (!validName(cleanName) || nameTaken(m_bandPresets, cleanName, id))
        return fail(error, "Invalid or duplicate band preset name");
    if (!validSystem(config))
        return fail(error, "Band preset has out-of-range settings");
    it.value().name = cleanName;
    it.value().config = config;
    if (error) error->clear();
    return true;
}

bool PresetManager::deleteChannelPreset(const QString &id)
{
    return m_channelPresets.remove(id) > 0;
}

bool PresetManager::deleteBandPreset(const QString &id)
{
    return m_bandPresets.remove(id) > 0;
}

bool PresetManager::applyChannelPreset(const QString &id, int channelIndex,
                                       SystemConfig &active, QString *error) const
{
    if (channelIndex < 0 || channelIndex >= kChannelCount)
        return fail(error, "Channel index must be between 0 and 3");
    const auto it = m_channelPresets.constFind(id);
    if (it == m_channelPresets.cend())
        return fail(error, "Channel preset not found: " + id);
    active.channels[channelIndex] = it.value().config;
    if (error) error->clear();
    return true;
}

bool PresetManager::applyBandPreset(const QString &id, SystemConfig &active,
                                    QString *error) const
{
    const auto it = m_bandPresets.constFind(id);
    if (it == m_bandPresets.cend())
        return fail(error, "Band preset not found: " + id);
    active = it.value().config;
    if (error) error->clear();
    return true;
}

bool PresetManager::getChannelPreset(const QString &id, ChannelPreset &out) const
{
    const auto it = m_channelPresets.constFind(id);
    if (it == m_channelPresets.cend()) return false;
    out = it.value();
    return true;
}

bool PresetManager::getBandPreset(const QString &id, BandPreset &out) const
{
    const auto it = m_bandPresets.constFind(id);
    if (it == m_bandPresets.cend()) return false;
    out = it.value();
    return true;
}

QStringList PresetManager::channelPresetIds() const
{
    QStringList ids = m_channelPresets.keys();
    ids.sort();
    return ids;
}

QStringList PresetManager::bandPresetIds() const
{
    QStringList ids = m_bandPresets.keys();
    ids.sort();
    return ids;
}

} // namespace BIB
