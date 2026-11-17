#include "ConfigManager.h"

#include <QCoreApplication>
#include <QDebug>
#include <QTemporaryDir>
#include <cmath>

using namespace BIB;

static bool closeTo(double a, double b) { return std::abs(a - b) < 1e-8; }

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTemporaryDir temporary;
    if (!temporary.isValid()) qFatal("Temporary directory unavailable");

    QString error;
    ConfigManager config(temporary.path());
    if (!config.loadSession(&error)) qFatal("Initial load: %s", qPrintable(error));
    if (!config.setEqGain(0, 2, 6.0, &error)) qFatal("EQ set: %s", qPrintable(error));
    if (!closeTo(config.active().channels[0].eqGainDb[2], 6.0))
        qFatal("CH1 was not updated");
    if (!closeTo(config.active().channels[1].eqGainDb[2], 0.0))
        qFatal("CH2 unexpectedly changed");
    qInfo() << "PASS: Independent EQ updates";

    if (config.setEqGain(0, 2, 30.0, &error)) qFatal("Invalid EQ was accepted");
    if (!closeTo(config.active().channels[0].eqGainDb[2], 6.0))
        qFatal("Invalid EQ altered state");
    qInfo() << "PASS: Invalid EQ rejected";

    ChannelConfig snapshot = config.active().channels[0];
    if (!config.applyChannel(2, snapshot, "CP-test", &error))
        qFatal("Channel apply: %s", qPrintable(error));
    if (!closeTo(config.active().channels[2].eqGainDb[2], 6.0) ||
        !closeTo(config.active().channels[1].eqGainDb[2], 0.0))
        qFatal("Channel preset applied incorrectly");
    if (config.channelModified(2)) qFatal("Freshly applied preset marked modified");
    if (!config.setEffectEnabled(2, "reverb", true, &error))
        qFatal("Effect set: %s", qPrintable(error));
    if (!config.channelModified(2)) qFatal("Modified preset not marked modified");
    qInfo() << "PASS: Channel preset copy and modified status";

    SystemConfig band = config.active();
    if (!config.applyBand(band, "BP-test", &error))
        qFatal("Band apply: %s", qPrintable(error));
    if (config.bandModified()) qFatal("Fresh band preset marked modified");
    if (!config.setEqGain(1, 0, -2.0, &error) || !config.bandModified())
        qFatal("Band modifications not tracked");
    qInfo() << "PASS: Band preset modified status";

    if (!config.saveSession(&error)) qFatal("Session save: %s", qPrintable(error));
    ConfigManager restored(temporary.path());
    if (!restored.loadSession(&error)) qFatal("Session reload: %s", qPrintable(error));
    if (!closeTo(restored.active().channels[2].eqGainDb[2], 6.0) ||
        restored.bandPresetId() != "BP-test" || !restored.bandModified())
        qFatal("Session reload mismatch");
    qInfo() << "PASS: Active session persisted and restored";
    // Deleting a source preset removes stale references without modifying live audio.
    restored.forgetDeletedChannelPreset("CP-test");
    restored.forgetDeletedBandPreset("BP-test");
    if (!restored.channelPresetId(2).isEmpty() ||
        !restored.bandPresetId().isEmpty() ||
        !closeTo(restored.active().channels[2].eqGainDb[2], 6.0))
        qFatal("Deleting preset metadata unexpectedly changed active configuration");
    if (!restored.saveSession(&error)) qFatal("Save after deletion: %s", qPrintable(error));
    ConfigManager finalReload(temporary.path());
    if (!finalReload.loadSession(&error) ||
        !finalReload.channelPresetId(2).isEmpty() ||
        !finalReload.bandPresetId().isEmpty() ||
        !closeTo(finalReload.active().channels[2].eqGainDb[2], 6.0))
        qFatal("Deleted source references were not persisted");
    qInfo() << "PASS: Deleting source references retains active settings";
    qInfo() << "ALL CONFIG TESTS PASSED";
    return 0;
}
