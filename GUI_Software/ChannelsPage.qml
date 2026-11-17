import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page
    required property var appController
    signal channelSelected(int channelIndex)

    // The same channel identity colors will be reused on the detail screen.
    readonly property var channelColors: ["#E6CA58", "#59A6EC", "#F0A36B", "#68C6A9"]

    function getChannel(index) {
        const list = appController ? appController.channels : [];
        return index >= 0 && index < list.length ? list[index] : null;
    }

    function presetName(id) {
        if (!id || !appController)
            return "Custom";
        const presets = appController.channelPresets;
        for (let i = 0; i < presets.length; ++i) {
            if (presets[i].id === id)
                return presets[i].name;
        }
        return "Saved preset";
    }

    function bandPresetName() {
        if (!appController || !appController.activeBandPresetId)
            return "No band preset loaded";
        const presets = appController.bandPresets;
        for (let i = 0; i < presets.length; ++i) {
            if (presets[i].id === appController.activeBandPresetId)
                return presets[i].name + (appController.bandModified ? " · Modified" : "");
        }
        return "Band preset";
    }

    function eqSummary(channel) {
        if (!channel) return "Unavailable";
        if (!channel.eqEnabled) return "Bypassed";
        let changed = 0;
        for (let i = 0; i < channel.eqGainsDb.length; ++i) {
            if (Math.abs(channel.eqGainsDb[i]) > 0.001) ++changed;
        }
        return changed === 0 ? "Flat (0 dB)" : changed + " / 6 bands adjusted";
    }

    function effectsSummary(channel) {
        if (!channel) return "Unavailable";
        const active = [];
        if (channel.reverb.enabled) active.push("Reverb");
        if (channel.chorus.enabled) active.push("Chorus");
        if (channel.delay.enabled) active.push("Delay");
        return active.length ? active.join(" · ") : "All bypassed";
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                spacing: 3
                Label {
                    text: "CHANNELS"
                    color: "#FFFFFF"
                    font.bold: true
                    font.pixelSize: 23
                }
                Label {
                    text: "Four independent input processing channels"
                    color: "#A7B5C9"
                    font.pixelSize: 12
                }
            }
            Item { Layout.fillWidth: true }
            Label {
                text: page.bandPresetName()
                color: "#A7B5C9"
                font.pixelSize: 12
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            Repeater {
                model: 4
                delegate: Rectangle {
                    id: channelCard
                    required property int index
                    readonly property var channel: page.getChannel(index)
                    readonly property color accentColor: page.channelColors[index]
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumWidth: 110
                    color: "#172234"
                    radius: 12
                    border.width: cardMouse.containsMouse ? 2 : 1
                    border.color: cardMouse.containsMouse ? accentColor : "#324157"
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 10

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 60
                            color: channelCard.accentColor
                            radius: 6
                            ColumnLayout {
                                anchors.centerIn: parent
                                spacing: 1
                                Label {
                                    Layout.alignment: Qt.AlignHCenter
                                    text: "CH " + (channelCard.index + 1)
                                    color: "#101722"
                                    font.bold: true
                                    font.pixelSize: 20
                                }
                                Label {
                                    Layout.alignment: Qt.AlignHCenter
                                    text: "INPUT " + (channelCard.index + 1)
                                    color: "#182333"
                                    font.pixelSize: 11
                                }
                            }
                        }

                        Label {
                            text: "CURRENT CONFIGURATION"
                            color: "#A7B5C9"
                            font.pixelSize: 10
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            text: channelCard.channel
                                  ? (channelCard.channel.sourcePresetId
                                        ? page.presetName(channelCard.channel.sourcePresetId)
                                        : (page.appController.activeBandPresetId ? "Band configuration" : "Custom"))
                                    + (channelCard.channel.modified ? " · Modified" : "")
                                  : "Unavailable"
                            color: "#FFFFFF"
                            font.pixelSize: 13
                            font.bold: true
                            elide: Text.ElideRight
                        }

                        Rectangle { Layout.fillWidth: true; height: 1; color: "#344357" }

                        Label {
                            text: "SIX-BAND EQ"
                            color: "#A7B5C9"
                            font.pixelSize: 10
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            text: page.eqSummary(channelCard.channel)
                            color: "#FFFFFF"
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }

                        Label {
                            text: "ACTIVE EFFECTS"
                            color: "#A7B5C9"
                            font.pixelSize: 10
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            text: page.effectsSummary(channelCard.channel)
                            color: "#FFFFFF"
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }

                        Item { Layout.fillHeight: true }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 32
                            color: "#2B3C55"
                            radius: 6
                            Label {
                                anchors.centerIn: parent
                                text: "OPEN CHANNEL  ›"
                                color: "#FFFFFF"
                                font.bold: true
                                font.pixelSize: 11
                            }
                        }
                    }
                    MouseArea {
                        id: cardMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: page.channelSelected(channelCard.index)
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: "Select a channel to adjust its EQ, effects, or individual presets. Hardware gain is controlled separately."
            color: "#91A2B9"
            font.pixelSize: 11
            wrapMode: Text.WordWrap
        }
    }
}
