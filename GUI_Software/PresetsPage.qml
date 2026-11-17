import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page
    required property var appController
    signal channelPresetRequested(string id)
    signal bandPresetRequested(string id)
    signal bandPresetCreateRequested()

    readonly property var channels: appController ? appController.channelPresets : []
    readonly property var bands: appController ? appController.bandPresets : []

    function eqSummary(cfg) {
        if (!cfg || !cfg.eqGainsDb) return "Unavailable";
        if (!cfg.eqEnabled) return "EQ bypassed";
        let count = 0;
        for (let i = 0; i < cfg.eqGainsDb.length; ++i)
            if (Math.abs(Number(cfg.eqGainsDb[i])) > 0.001) ++count;
        return count === 0 ? "Flat EQ" : count + " / 6 EQ bands adjusted";
    }
    function fxSummary(cfg) {
        if (!cfg) return "Unavailable";
        const effects = [];
        if (cfg.reverb.enabled) effects.push("Reverb");
        if (cfg.chorus.enabled) effects.push("Chorus");
        if (cfg.delay.enabled) effects.push("Delay");
        return effects.length ? effects.join(" · ") : "No active effects";
    }

    function openCreate(kind) {
        if (kind === "band") {
            page.bandPresetCreateRequested();
            return;
        }
        createPopup.kind = kind;
        createPopup.open();
    }

    function confirmDelete(kind, id, name) {
        deletePopup.kind = kind;
        deletePopup.presetId = id;
        deletePopup.presetName = name;
        deletePopup.open();
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                spacing: 3
                Label {
                    text: "PRESET LIBRARY"
                    color: "#FFFFFF"
                    font.bold: true
                    font.pixelSize: 23
                }
                Label {
                    text: "Saved configurations · Select a preset to inspect and edit"
                    color: "#A7B5C9"
                    font.pixelSize: 12
                }
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "+ CHANNEL PRESET"
                onClicked: page.openCreate("channel")
            }
            Button {
                text: "+ BAND PRESET"
                onClicked: page.openCreate("band")
            }
        }

        ScrollView {
            id: scrollContainer
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            ColumnLayout {
                width: Math.max(0, scrollContainer.availableWidth)
                spacing: 11

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "INDIVIDUAL CHANNEL PRESETS"
                        font.pixelSize: 15
                        font.bold: true
                        color: "#B7D9FF"
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: page.channels.length + " saved"
                        font.pixelSize: 11
                        color: "#A7B5C9"
                    }
                }
                Label {
                    visible: page.channels.length === 0
                    text: "No channel presets yet. Create one from any active channel."
                    color: "#91A2B9"
                    font.pixelSize: 12
                }
                Repeater {
                    model: page.channels
                    delegate: Rectangle {
                        id: presetRow
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 77
                        color: presetMouse.containsMouse ? "#23354D" : "#192638"
                        border.color: presetMouse.containsMouse ? "#77B5F1" : "#344357"
                        border.width: 1
                        radius: 9
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 12
                            Rectangle {
                                Layout.preferredWidth: 5
                                Layout.fillHeight: true
                                color: "#59A6EC"
                                radius: 2
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 5
                                Label {
                                    Layout.fillWidth: true
                                    text: presetRow.modelData.name
                                    font.pixelSize: 15
                                    font.bold: true
                                    color: "#FFFFFF"
                                    elide: Text.ElideRight
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: page.eqSummary(presetRow.modelData.config)
                                          + "  |  " + page.fxSummary(presetRow.modelData.config)
                                    color: "#A7B5C9"
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }
                            }
                            // Reserve room for Delete, which must not be covered by MouseArea.
                            Item { Layout.preferredWidth: 100 }
                        }
                        MouseArea {
                            id: presetMouse
                            anchors.fill: parent
                            anchors.rightMargin: 105
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: page.channelPresetRequested(presetRow.modelData.id)
                        }
                        Button {
                            text: "DELETE"
                            width: 88
                            height: 35
                            anchors.right: parent.right
                            anchors.rightMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            onClicked: page.confirmDelete("channel", presetRow.modelData.id,
                                                          presetRow.modelData.name)
                        }
                    }
                }

                Item { Layout.preferredHeight: 10 }

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "BAND PRESETS · FOUR CHANNELS"
                        font.pixelSize: 15
                        font.bold: true
                        color: "#FFD8A0"
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: page.bands.length + " saved"
                        font.pixelSize: 11
                        color: "#A7B5C9"
                    }
                }
                Label {
                    visible: page.bands.length === 0
                    text: "No band presets yet. Save a snapshot of all four active channels."
                    color: "#91A2B9"
                    font.pixelSize: 12
                }
                Repeater {
                    model: page.bands
                    delegate: Rectangle {
                        id: bandRow
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 89
                        color: bandMouse.containsMouse ? "#2F3343" : "#192638"
                        border.color: bandMouse.containsMouse ? "#FFD18A" : "#344357"
                        border.width: 1
                        radius: 9
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 12
                            Rectangle {
                                Layout.preferredWidth: 5
                                Layout.fillHeight: true
                                color: "#F0A36B"
                                radius: 2
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 5
                                Label {
                                    text: bandRow.modelData.name
                                    font.pixelSize: 15
                                    font.bold: true
                                    color: "#FFFFFF"
                                }
                                Label {
                                    text: "Complete snapshot: 4 inputs · EQ · Reverb · Chorus · Delay"
                                    color: "#A7B5C9"
                                    font.pixelSize: 11
                                }
                                RowLayout {
                                    spacing: 6
                                    Repeater {
                                        model: ["#E6CA58", "#59A6EC", "#F0A36B", "#68C6A9"]
                                        delegate: Rectangle {
                                            required property int index
                                            required property var modelData
                                            Layout.preferredWidth: 42
                                            Layout.preferredHeight: 15
                                            radius: 3
                                            color: modelData
                                            Label {
                                                anchors.centerIn: parent
                                                text: "CH" + (index + 1)
                                                font.pixelSize: 9
                                                color: "#12202D"
                                                font.bold: true
                                            }
                                        }
                                    }
                                }
                            }
                            Item { Layout.fillWidth: true }
                            Item { Layout.preferredWidth: 100 }
                        }
                        MouseArea {
                            id: bandMouse
                            anchors.fill: parent
                            anchors.rightMargin: 105
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: page.bandPresetRequested(bandRow.modelData.id)
                        }
                        Button {
                            text: "DELETE"
                            width: 88
                            height: 35
                            anchors.right: parent.right
                            anchors.rightMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            onClicked: page.confirmDelete("band", bandRow.modelData.id,
                                                          bandRow.modelData.name)
                        }
                    }
                }
                Item { Layout.preferredHeight: 14 }
            }
        }
        Label {
            Layout.fillWidth: true
            text: "Editing a saved preset changes the library only. Applying presets to active channels is separate."
            color: "#91A2B9"
            font.pixelSize: 11
            wrapMode: Text.WordWrap
        }
        Label {
            Layout.fillWidth: true
            visible: page.appController && page.appController.errorMessage !== ""
            text: page.appController ? page.appController.errorMessage : ""
            color: "#FFBF75"
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }

    Popup {
        id: createPopup
        property string kind: "channel"
        modal: true
        focus: true
        parent: Overlay.overlay
        x: (parent.width - width) / 2
        y: (parent.height - height) / 2
        width: 460
        height: 303
        padding: 18
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        background: Rectangle {
            color: "#1B2A3F"
            border.color: "#5B7492"
            radius: 10
        }
        onOpened: {
            createName.text = kind === "channel" ? "Channel Preset" : "Band Preset";
            createName.forceActiveFocus();
        }
        ColumnLayout {
            anchors.fill: parent
            spacing: 11
            Label {
                text: "SAVE CHANNEL PRESET"
                color: "#FFFFFF"
                font.bold: true
                font.pixelSize: 18
            }
            Label {
                Layout.fillWidth: true
                text: "Copy one active channel into a new saved preset."
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                color: "#A7B5C9"
            }
            TextField {
                id: createName
                Layout.fillWidth: true
                maximumLength: 32
                placeholderText: "Preset name"
                selectByMouse: true
            }
            ComboBox {
                id: sourceChannel
                Layout.fillWidth: true
                visible: createPopup.kind === "channel"
                model: ["Channel 1", "Channel 2", "Channel 3", "Channel 4"]
            }
            Label {
                Layout.fillWidth: true
                visible: page.appController && page.appController.errorMessage !== ""
                text: page.appController ? page.appController.errorMessage : ""
                font.pixelSize: 11
                color: "#FFBF75"
                wrapMode: Text.WordWrap
            }
            Item { Layout.fillHeight: true }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Button {
                    text: "CANCEL"
                    onClicked: createPopup.close()
                }
                Button {
                    text: "SAVE NEW PRESET"
                    enabled: createName.text.trim().length > 0
                    onClicked: {
                        const id = page.appController.saveChannelPreset(
                            sourceChannel.currentIndex, createName.text.trim());
                        if (id !== "") {
                            createPopup.close();
                            page.channelPresetRequested(id);
                        }
                    }
                }
            }
        }
    }

    Popup {
        id: deletePopup
        property string kind: "channel"
        property string presetId: ""
        property string presetName: ""
        modal: true
        focus: true
        parent: Overlay.overlay
        x: (parent.width - width) / 2
        y: (parent.height - height) / 2
        width: Math.min(440, parent.width - 30)
        height: 232
        padding: 18
        closePolicy: Popup.CloseOnEscape
        background: Rectangle {
            color: "#1B2A3F"
            border.color: "#E7A4A4"
            radius: 10
        }
        ColumnLayout {
            anchors.fill: parent
            spacing: 12
            Label {
                text: "DELETE " + (deletePopup.kind === "band" ? "BAND" : "CHANNEL") + " PRESET?"
                color: "#FFFFFF"
                font.pixelSize: 18
                font.bold: true
            }
            Label {
                Layout.fillWidth: true
                text: "Permanently delete “" + deletePopup.presetName
                      + "”? This cannot be undone. Existing band snapshots and active settings will remain unchanged."
                color: "#CED6E3"
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            Item { Layout.fillHeight: true }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Button {
                    text: "CANCEL"
                    onClicked: deletePopup.close()
                }
                Button {
                    text: "DELETE PRESET"
                    onClicked: {
                        const ok = deletePopup.kind === "band"
                            ? page.appController.deleteBandPreset(deletePopup.presetId)
                            : page.appController.deleteChannelPreset(deletePopup.presetId);
                        if (ok) deletePopup.close();
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                visible: page.appController && page.appController.errorMessage !== ""
                text: page.appController ? page.appController.errorMessage : ""
                color: "#FFBF75"
                wrapMode: Text.WordWrap
                font.pixelSize: 11
            }
        }
    }
}
