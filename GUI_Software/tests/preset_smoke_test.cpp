#include "PresetManager.h"

#include <QCoreApplication>
#include <QDebug>
#include <QTemporaryDir>
#include <cmath>

using namespace BIB;

static bool near(double actual, double expected)
{
    return std::abs(actual - expected) < 0.00001;
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName("BIBPresetTest");

    QTemporaryDir temporary;
    if (!temporary.isValid()) qFatal("Could not create test directory");

    QString error;
    PresetManager presets(temporary.path());
    if (!presets.load(&error)) qFatal("Initial load failed: %s", qPrintable(error));

    SystemConfig active;  // Four channels: flat EQ, effects disabled.
    active.channels[0].eqGainDb[2] = 6.0;
    active.channels[0].reverb.enabled = true;
    active.channels[0].reverb.wetMix = 0.25;

    const QString channelId = presets.createChannelPreset(
        "Acoustic Guitar", active.channels[0], &error);
    if (channelId.isEmpty()) qFatal("Creating channel preset failed: %s", qPrintable(error));

    // Band snapshot deliberately contains a different second channel.
    active.channels[1].eqGainDb[1] = -3.0;
    const QString bandId = presets.createBandPreset("Band Practice", active, &error);
    if (bandId.isEmpty()) qFatal("Creating band preset failed: %s", qPrintable(error));

    // Invalid EQ values must not be saved.
    ChannelConfig invalid = active.channels[0];
    invalid.eqGainDb[0] = 30.0;
    if (!presets.createChannelPreset("Invalid EQ", invalid, &error).isEmpty())
        qFatal("Validation failed to reject 30 dB EQ setting");

    if (!presets.save(&error)) qFatal("Saving presets failed: %s", qPrintable(error));
    qInfo().noquote() << "Saved libraries to" << presets.storageDirectory();

    // Simulate a new application process / restart by creating a fresh manager.
    PresetManager restored(temporary.path());
    if (!restored.load(&error)) qFatal("Reload failed: %s", qPrintable(error));

    SystemConfig target;
    target.channels[0].eqGainDb[2] = -8.0;
    if (!restored.applyChannelPreset(channelId, 2, target, &error))
        qFatal("Channel preset application failed: %s", qPrintable(error));
    if (!near(target.channels[2].eqGainDb[2], 6.0) ||
        !near(target.channels[0].eqGainDb[2], -8.0) ||
        !target.channels[2].reverb.enabled)
        qFatal("Applying channel preset changed the wrong channels");
    qInfo() << "PASS: Channel preset applied to CH3 without changing CH1";

    if (!restored.applyBandPreset(bandId, target, &error))
        qFatal("Band preset application failed: %s", qPrintable(error));
    if (!near(target.channels[0].eqGainDb[2], 6.0) ||
        !near(target.channels[1].eqGainDb[1], -3.0) ||
        !near(target.channels[2].eqGainDb[2], 0.0))
        qFatal("Band preset did not restore all four channels");
    qInfo() << "PASS: Band preset restored all four channels";

    if (!restored.renameChannelPreset(channelId, "Warm Guitar", &error) ||
        !restored.save(&error))
        qFatal("Renaming/saving failed: %s", qPrintable(error));
    ChannelPreset renamed;
    if (!restored.getChannelPreset(channelId, renamed) ||
        renamed.name != "Warm Guitar")
        qFatal("Renamed preset not found");
    qInfo() << "PASS: Preset rename preserved original ID";

    PresetManager afterRename(temporary.path());
    if (!afterRename.load(&error))
        qFatal("Reload after rename failed: %s", qPrintable(error));
    ChannelPreset persisted;
    if (!afterRename.getChannelPreset(channelId, persisted) ||
        persisted.name != "Warm Guitar")
        qFatal("Renamed preset was not persisted to JSON");
    qInfo() << "PASS: Renamed preset persisted after restart";

    if (afterRename.applyChannelPreset(channelId, 4, target, &error))
        qFatal("Channel index 4 should be rejected");
    qInfo() << "PASS: Invalid channel index rejected";

    qInfo() << "ALL PRESET TESTS PASSED";
    return 0;
}
