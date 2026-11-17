#include "PresetManager.h"

#include <QCoreApplication>
#include <QDebug>
#include <QTemporaryDir>
#include <cmath>

using namespace BIB;

static void require(bool condition, const char *message)
{
    if (!condition) qFatal("PRESET EDIT TEST FAILED: %s", message);
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir temp;
    require(temp.isValid(), "Temporary directory unavailable");

    QString err;
    PresetManager store(temp.path());
    require(store.load(&err), "Initial library load");

    SystemConfig live;
    live.channels[0].eqGainDb[0] = 2.0;
    const QString cid = store.createChannelPreset("Guitar", live.channels[0], &err);
    const QString bid = store.createBandPreset("Rehearsal", live, &err);
    require(!cid.isEmpty() && !bid.isEmpty(), "Preset creation");
    require(store.save(&err), "Initial JSON save");

    ChannelConfig edited = live.channels[0];
    edited.eqGainDb[0] = -3.5;
    edited.reverb.enabled = true;
    edited.reverb.wetMix = 0.4;
    require(store.updateChannelPreset(cid, "Guitar Revised", edited, &err),
            "Update existing channel preset");

    SystemConfig bandEdited = live;
    bandEdited.channels[3].eqGainDb[5] = 7.0;
    bandEdited.channels[2].chorus.enabled = true;
    require(store.updateBandPreset(bid, "Rehearsal Revised", bandEdited, &err),
            "Update existing band preset");
    require(live.channels[0].eqGainDb[0] == 2.0 &&
            live.channels[3].eqGainDb[5] == 0.0,
            "Saved preset edits must not mutate live config");

    ChannelConfig invalid = edited;
    invalid.eqGainDb[2] = 99.0;
    require(!store.updateChannelPreset(cid, "Invalid", invalid, &err),
            "Out-of-range EQ rejected");
    require(!store.updateChannelPreset(cid, "", edited, &err),
            "Blank preset names rejected");
    require(store.save(&err), "Updated JSON save");

    PresetManager reloaded(temp.path());
    require(reloaded.load(&err), "Reload library");
    ChannelPreset c;
    BandPreset b;
    require(reloaded.getChannelPreset(cid, c), "Channel preset preserved ID");
    require(reloaded.getBandPreset(bid, b), "Band preset preserved ID");
    require(c.name == "Guitar Revised" && c.config.eqGainDb[0] == -3.5 &&
            c.config.reverb.enabled && std::abs(c.config.reverb.wetMix - .4) < .0001,
            "Saved channel values survive restart");
    require(b.name == "Rehearsal Revised" && b.config.channels[3].eqGainDb[5] == 7.0 &&
            b.config.channels[2].chorus.enabled,
            "Saved band values survive restart");
    // A band built using a channel preset copies the channel settings.
    // Removing the original channel preset must not break the band snapshot.
    ChannelPreset original;
    require(reloaded.getChannelPreset(cid, original), "Source channel exists");
    SystemConfig composed;
    composed.channels[1] = original.config;
    composed.channels[3].eqGainDb[0] = 9.0;
    const QString composedId = reloaded.createBandPreset("From channel presets", composed, &err);
    require(!composedId.isEmpty(), "Create a composed band snapshot");
    require(reloaded.deleteChannelPreset(cid), "Delete source channel preset");
    require(reloaded.save(&err), "Persist source deletion");

    PresetManager afterDeletion(temp.path());
    require(afterDeletion.load(&err), "Reload after source deletion");
    require(!afterDeletion.getChannelPreset(cid, original), "Deleted source absent");
    BandPreset stillPresent;
    require(afterDeletion.getBandPreset(composedId, stillPresent), "Band survives source deletion");
    require(stillPresent.config.channels[1].eqGainDb[0] == -3.5 &&
            stillPresent.config.channels[1].reverb.enabled &&
            stillPresent.config.channels[3].eqGainDb[0] == 9.0,
            "Band retains copied channel settings");
    require(afterDeletion.deleteBandPreset(composedId), "Delete band preset");
    require(afterDeletion.save(&err), "Persist band deletion");
    PresetManager afterBandDeletion(temp.path());
    require(afterBandDeletion.load(&err), "Reload after band deletion");
    require(!afterBandDeletion.getBandPreset(composedId, stillPresent),
            "Deleted band preset stays deleted");

    qInfo() << "ALL PRESET EDIT TESTS PASSED";
    return 0;
}
