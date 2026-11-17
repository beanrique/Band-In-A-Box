import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page
    required property var appController
    signal channelRequested(int index)
    signal cancelRequested()
    signal presetSaved()

    readonly property var draft: appController ? appController.presetDraft : ({})
    readonly property var channelColors: ["#E6CA58", "#59A6EC", "#F0A36B", "#68C6A9"]
    readonly property var availableChannelPresets: appController ? appController.channelPresets : []
    readonly property var presetChoices: [{"id": "", "name": "Choose channel preset…"}]
                                             .concat(availableChannelPresets)

    function channelConfig(index) {
        return draft && draft.channels && draft.channels.length > index
               ? draft.channels[index] : null;
    }
    function eqSummary(channel) {
        if (!channel) return "Unavailable";
        if (!channel.eqEnabled) return "EQ bypassed";
        let changed = 0;
        for (let i = 0; i < channel.eqGainsDb.length; ++i)
            if (Math.abs(Number(channel.eqGainsDb[i])) > 0.001) ++changed;
        return changed ? changed + " / 6 adjusted" : "Flat EQ";
    }
    function fxSummary(channel) {
        if (!channel) return "Unavailable";
        const active = [];
        if (channel.reverb.enabled) active.push("Reverb");
        if (channel.chorus.enabled) active.push("Chorus");
        if (channel.delay.enabled) active.push("Delay");
        return active.length ? active.join(" · ") : "None enabled";
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            Button {
                text: "‹ PRESETS"
                onClicked: page.cancelRequested()
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    text: "BAND PRESET OVERVIEW"
                    font.pixelSize: 20
                    font.bold: true
                    color: "#FFFFFF"
                }
                Label {
                    text: "Copy saved channel presets into CH1–CH4 or edit EQ and effects manually."
                    font.pixelSize: 11
                    color: "#A7B5C9"
                }
            }
            Label {
                text: page.draft && page.draft.isNew
                      ? "NEW PRESET · NOT APPLIED" : "LIBRARY COPY · NOT APPLIED"
                font.pixelSize: 11
                color: "#FFD8A0"
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: "PRESET NAME"
                color: "#A7B5C9"
                font.pixelSize: 11
            }
            TextField {
                id: bandName
                Layout.fillWidth: true
                maximumLength: 32
                placeholderText: "Band preset name"
                onTextEdited: {
                    if (page.appController) page.appController.setDraftName(text);
                }
                Component.onCompleted: {
                    if (page.draft) text = page.draft.name || "";
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10
            Repeater {
                model: 4
                delegate: Rectangle {
                    id: card
                    required property int index
                    readonly property color accent: page.channelColors[index]
                    readonly property var config: page.channelConfig(index)
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumWidth: 110
                    color: "#192638"
                    border.width: 1
                    border.color: "#344357"
                    radius: 9
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 9
                        spacing: 6
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 47
                            radius: 5
                            color: card.accent
                            Label {
                                anchors.centerIn: parent
                                text: "CH " + (card.index + 1)
                                color: "#101722"
                                font.bold: true
                                font.pixelSize: 20
                            }
                        }
                        Label {
                            text: "EQUALIZER"
                            color: "#A7B5C9"
                            font.pixelSize: 10
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            text: page.eqSummary(card.config)
                            color: "#FFFFFF"
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            text: "EFFECTS"
                            color: "#A7B5C9"
                            font.pixelSize: 10
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            text: page.fxSummary(card.config)
                            color: "#FFFFFF"
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            text: "COPY CHANNEL PRESET"
                            color: "#A7B5C9"
                            font.pixelSize: 10
                            font.bold: true
                        }
                        ComboBox {
                            id: presetPicker
                            Layout.fillWidth: true
                            Layout.preferredHeight: 38
                            model: page.presetChoices
                            textRole: "name"
                            valueRole: "id"
                            enabled: page.availableChannelPresets.length > 0
                            onActivated: function(index) {
                                if (index > 0) {
                                    page.appController.copyChannelPresetToBandDraft(
                                        card.index, currentValue);
                                    // Reset the picker after copying. The draft stores the result.
                                    currentIndex = 0;
                                }
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: page.draft && page.draft.sources
                                  ? page.draft.sources[card.index] : ""
                            color: "#B7D9FF"
                            font.pixelSize: 10
                            elide: Text.ElideRight
                        }
                        Item { Layout.fillHeight: true }
                        Rectangle {
                            id: editButton
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            radius: 5
                            color: editMouse.containsMouse ? "#436084" : "#31465F"
                            Label {
                                anchors.centerIn: parent
                                text: "EDIT EQ / EFFECTS  ›"
                                color: "#FFFFFF"
                                font.pixelSize: 11
                                font.bold: true
                            }
                            MouseArea {
                                id: editMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: page.channelRequested(card.index)
                            }
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: "Channel presets are copied, not linked. Saving stores four independent snapshots and does not affect live audio."
                color: "#91A2B9"
                wrapMode: Text.WordWrap
                font.pixelSize: 11
            }
            Button {
                text: "CANCEL"
                onClicked: page.cancelRequested()
            }
            Button {
                text: page.draft && page.draft.isNew ? "CREATE BAND PRESET" : "SAVE BAND PRESET"
                enabled: bandName.text.trim().length > 0
                onClicked: {
                    page.appController.setDraftName(bandName.text.trim());
                    if (page.appController.savePresetEdit()) page.presetSaved();
                }
            }
        }
        Label {
            visible: page.appController && page.appController.errorMessage !== ""
            Layout.fillWidth: true
            text: page.appController ? page.appController.errorMessage : ""
            color: "#FFBF75"
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}
