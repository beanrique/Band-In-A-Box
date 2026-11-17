import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page
    required property var appController
    required property int channelIndex
    // live = active CH1-4, channelPreset = saved single-channel draft,
    // bandPreset = one channel inside a saved four-channel draft.
    property string mode: "live"
    readonly property bool editingPreset: mode !== "live"
    readonly property var draft: appController ? appController.presetDraft : ({})
    signal backRequested()
    signal presetSaved()

    readonly property var colors: ["#E6CA58", "#59A6EC", "#F0A36B", "#68C6A9"]
    readonly property color accentColor: colors[channelIndex]
    readonly property var channel: editingPreset
        ? (draft && draft.channels && draft.channels.length > channelIndex
            ? draft.channels[channelIndex] : null)
        : (appController && appController.channels.length > channelIndex
            ? appController.channels[channelIndex] : null)
    property string activeTab: "eq"

    // Three familiar frequency regions, each with two fixed-centre EQ bands.
    readonly property var eqGroups: [
        { title: "BASS", color: "#F0A69E" },
        { title: "MIDRANGE", color: "#B5DB95" },
        { title: "TREBLE", color: "#91C9F0" }
    ]
    readonly property var eqBandNames: [
        "Low Bass", "Upper Bass", "Low Midrange",
        "Upper Midrange", "Lower Treble", "Upper Treble"
    ]

    function presetName(id) {
        if (!id || !appController) return "Custom";
        const presets = appController.channelPresets;
        for (let i = 0; i < presets.length; ++i)
            if (presets[i].id === id) return presets[i].name;
        return "Saved preset";
    }

    // One set of EQ and effects controls, with interchangeable data destinations.
    function changeEqGain(band, gain) {
        if (editingPreset)
            appController.setDraftEqGain(channelIndex, band, gain);
        else
            appController.setEqGain(channelIndex, band, gain);
    }
    function changeEqEnabled(enabled) {
        if (editingPreset)
            appController.setDraftEqEnabled(channelIndex, enabled);
        else
            appController.setEqEnabled(channelIndex, enabled);
    }
    function changeResetEq() {
        if (editingPreset)
            appController.resetDraftEq(channelIndex);
        else
            appController.resetEq(channelIndex);
    }
    function changeEffectEnabled(effect, enabled) {
        if (editingPreset)
            appController.setDraftEffectEnabled(channelIndex, effect, enabled);
        else
            appController.setEffectEnabled(channelIndex, effect, enabled);
    }
    function changeEffectMix(effect, value) {
        if (editingPreset)
            appController.setDraftEffectWetMix(channelIndex, effect, value);
        else
            appController.setEffectWetMix(channelIndex, effect, value);
    }

    function formatFrequency(hz) {
        return hz >= 1000 ? (hz / 1000) + " kHz" : hz + " Hz";
    }

    function formatGain(value) {
        const n = Number(value);
        return (n > 0 ? "+" : "") + n.toFixed(1) + " dB";
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Button {
                text: page.editingPreset
                      ? (page.mode === "bandPreset" ? "‹ BAND PRESET" : "‹ PRESETS")
                      : "‹ CHANNELS"
                onClicked: page.backRequested()
            }
            Rectangle {
                color: page.accentColor
                radius: 5
                Layout.preferredWidth: 5
                Layout.preferredHeight: 35
            }
            ColumnLayout {
                spacing: 2
                Label {
                    text: page.editingPreset
                          ? (page.mode === "channelPreset"
                              ? "CHANNEL PRESET · " + (page.draft.name || "")
                              : (page.draft.name || "BAND PRESET") + " · CH " + (page.channelIndex + 1))
                          : "CHANNEL " + (page.channelIndex + 1)
                    color: "#FFFFFF"
                    font.bold: true
                    font.pixelSize: 22
                }
                Label {
                    text: page.editingPreset
                          ? "Editing saved configuration · Not applied to live audio"
                          : (page.channel
                              ? page.presetName(page.channel.sourcePresetId)
                                  + (page.channel.modified ? " · Modified" : "")
                              : "No configuration available")
                    color: "#A7B5C9"
                    font.pixelSize: 11
                }
            }
            Item { Layout.fillWidth: true }
            Label {
                text: page.editingPreset
                    ? "PRESET DRAFT · SAVE TO STORE CHANGES"
                    : "DSP NOT CONNECTED · SETTINGS SAVED LOCALLY"
                color: "#FFBF75"
                font.pixelSize: 10
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: page.editingPreset
                       ? [ { key: "eq", title: "EQUALIZER" },
                           { key: "effects", title: "EFFECTS" } ]
                       : [ { key: "eq", title: "EQUALIZER" },
                           { key: "effects", title: "EFFECTS" },
                           { key: "presets", title: "CHANNEL PRESETS" } ]
                delegate: Rectangle {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredHeight: 38
                    radius: 6
                    color: page.activeTab === modelData.key ? "#334D6B" : "#1B283B"
                    border.color: page.activeTab === modelData.key ? page.accentColor : "#344357"
                    border.width: page.activeTab === modelData.key ? 2 : 1
                    Label {
                        anchors.centerIn: parent
                        text: modelData.title
                        color: "#FFFFFF"
                        font.bold: true
                        font.pixelSize: 12
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: page.activeTab = modelData.key
                    }
                }
            }
        }

        ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            ColumnLayout {
                width: scroll.availableWidth
                spacing: 12

                // EQ: all six bands are independently adjustable. No graph or volume control.
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 12
                    visible: page.activeTab === "eq"
                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "Six-band equalizer"
                            color: "#FFFFFF"
                            font.bold: true
                            font.pixelSize: 17
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            text: page.channel && page.channel.eqEnabled ? "ENABLED" : "BYPASSED"
                            color: "#A7B5C9"
                            font.pixelSize: 11
                        }
                        Switch {
                            checked: page.channel ? page.channel.eqEnabled : false
                            onToggled: page.changeEqEnabled(checked)
                        }
                    }
                    GridLayout {
                        Layout.fillWidth: true
                        columns: 3
                        columnSpacing: 10
                        rowSpacing: 10
                        Repeater {
                            model: page.eqGroups
                            delegate: ColumnLayout {
                                id: eqGroup
                                required property int index
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignTop
                                spacing: 8

                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 34
                                    color: "#243244"
                                    border.color: eqGroup.modelData.color
                                    border.width: 1
                                    radius: 6
                                    Label {
                                        anchors.centerIn: parent
                                        text: eqGroup.modelData.title
                                        color: eqGroup.modelData.color
                                        font.pixelSize: 12
                                        font.bold: true
                                    }
                                }

                                Repeater {
                                    model: 2
                                    delegate: Rectangle {
                                        id: bandTile
                                        required property int index
                                        readonly property int eqIndex: eqGroup.index * 2 + index
                                        readonly property real gain: page.channel
                                            ? Number(page.channel.eqGainsDb[eqIndex]) : 0
                                        readonly property int centerHz: page.appController
                                            ? Number(page.appController.eqBandFrequenciesHz[eqIndex]) : 0
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 117
                                        color: "#1A273A"
                                        border.color: "#344357"
                                        radius: 8

                                        ColumnLayout {
                                            anchors.fill: parent
                                            anchors.margins: 10
                                            spacing: 3
                                            RowLayout {
                                                Layout.fillWidth: true
                                                Label {
                                                    text: page.eqBandNames[bandTile.eqIndex]
                                                    font.pixelSize: 12
                                                    font.bold: true
                                                    color: "#FFFFFF"
                                                }
                                                Item { Layout.fillWidth: true }
                                                Label {
                                                    text: page.formatGain(bandTile.gain)
                                                    color: eqGroup.modelData.color
                                                    font.pixelSize: 12
                                                    font.bold: true
                                                }
                                            }
                                            Label {
                                                text: "Center frequency: " + page.formatFrequency(bandTile.centerHz)
                                                font.pixelSize: 11
                                                color: "#A7B5C9"
                                            }
                                            Slider {
                                                Layout.fillWidth: true
                                                from: -12
                                                to: 12
                                                stepSize: 0.5
                                                value: bandTile.gain
                                                enabled: page.channel !== null
                                                // Update on user input, not on binding refresh.
                                                onMoved: page.changeEqGain(bandTile.eqIndex, value)
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "Fixed EQ centers shown above; filter bandwidths await DSP implementation."
                            font.pixelSize: 11
                            color: "#91A2B9"
                        }
                        Item { Layout.fillWidth: true }
                        Button {
                            text: "RESET TO 0 dB"
                            onClicked: page.changeResetEq()
                        }
                    }
                }

                // Effects: the current backend supports enable/bypass and wet/dry mix.
                ColumnLayout {
                    Layout.fillWidth: true
                    visible: page.activeTab === "effects"
                    spacing: 10
                    Label {
                        text: "Channel effects"
                        color: "#FFFFFF"
                        font.bold: true
                        font.pixelSize: 17
                    }
                    Label {
                        text: "Enable each effect and adjust its wet/dry mix. Advanced effect parameters will be added once DSP algorithms are selected."
                        color: "#A7B5C9"
                        font.pixelSize: 11
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }
                    Repeater {
                        model: [
                            { key: "reverb", title: "REVERB" },
                            { key: "chorus", title: "CHORUS" },
                            { key: "delay", title: "DELAY" }
                        ]
                        delegate: Rectangle {
                            id: effectTile
                            required property var modelData
                            readonly property var effect: page.channel
                                ? page.channel[modelData.key] : null
                            Layout.fillWidth: true
                            Layout.preferredHeight: 91
                            color: "#1A273A"
                            border.color: "#344357"
                            radius: 8
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 11
                                spacing: 5
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label {
                                        text: effectTile.modelData.title
                                        font.pixelSize: 14
                                        color: "#FFFFFF"
                                        font.bold: true
                                    }
                                    Item { Layout.fillWidth: true }
                                    Label {
                                        text: effectTile.effect && effectTile.effect.enabled ? "ON" : "BYPASSED"
                                        color: "#A7B5C9"
                                        font.pixelSize: 11
                                    }
                                    Switch {
                                        checked: effectTile.effect ? effectTile.effect.enabled : false
                                        onToggled: page.changeEffectEnabled(
                                                       effectTile.modelData.key, checked)
                                    }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label {
                                        text: "WET / DRY"
                                        color: "#A7B5C9"
                                        font.pixelSize: 10
                                    }
                                    Slider {
                                        Layout.fillWidth: true
                                        from: 0
                                        to: 1
                                        stepSize: 0.05
                                        value: effectTile.effect ? effectTile.effect.wetMix : 0
                                        onMoved: page.changeEffectMix(effectTile.modelData.key, value)
                                    }
                                    Label {
                                        Layout.preferredWidth: 44
                                        horizontalAlignment: Text.AlignRight
                                        text: effectTile.effect
                                            ? Math.round(effectTile.effect.wetMix * 100) + "%" : "0%"
                                        color: "#FFFFFF"
                                        font.pixelSize: 11
                                    }
                                }
                            }
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    visible: !page.editingPreset && page.activeTab === "presets"
                    spacing: 14
                    Label {
                        text: "Individual channel presets"
                        color: "#FFFFFF"
                        font.bold: true
                        font.pixelSize: 17
                    }
                    Label {
                        Layout.fillWidth: true
                        text: "Save or load settings for Channel " + (page.channelIndex + 1)
                              + ". These presets can later be applied to other channels from Mixer."
                        color: "#A7B5C9"
                        wrapMode: Text.WordWrap
                        font.pixelSize: 12
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "NAME"; color: "#A7B5C9" }
                        TextField {
                            id: presetNameField
                            Layout.fillWidth: true
                            text: "Channel " + (page.channelIndex + 1) + " Preset"
                            maximumLength: 32
                            placeholderText: "New preset name"
                        }
                        Button {
                            text: "SAVE NEW"
                            enabled: presetNameField.text.trim().length > 0
                            onClicked: page.appController.saveChannelPreset(
                                           page.channelIndex, presetNameField.text.trim())
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "LOAD"; color: "#A7B5C9" }
                        ComboBox {
                            id: presetPicker
                            Layout.fillWidth: true
                            model: page.appController ? page.appController.channelPresets : []
                            textRole: "name"
                            valueRole: "id"
                        }
                        Button {
                            text: "APPLY TO CH " + (page.channelIndex + 1)
                            enabled: presetPicker.count > 0
                            onClicked: page.appController.loadChannelPreset(
                                           page.channelIndex, presetPicker.currentValue)
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        text: "Saving creates a separate snapshot. Editing the channel does not overwrite an existing preset."
                        color: "#91A2B9"
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: page.editingPreset
            spacing: 10
            TextField {
                id: presetNameEditor
                visible: page.mode === "channelPreset"
                Layout.fillWidth: true
                placeholderText: "Preset name"
                maximumLength: 32
                Component.onCompleted: {
                    if (page.mode === "channelPreset" && page.draft)
                        text = page.draft.name || "";
                }
            }
            Label {
                visible: page.mode === "bandPreset"
                Layout.fillWidth: true
                text: "Changes remain in the band preset draft until saved on its overview."
                color: "#A7B5C9"
                wrapMode: Text.WordWrap
                font.pixelSize: 11
            }
            Button {
                text: "CANCEL"
                visible: page.mode === "channelPreset"
                onClicked: page.backRequested()
            }
            Button {
                text: "SAVE PRESET"
                visible: page.mode === "channelPreset"
                enabled: presetNameEditor.text.trim().length > 0
                onClicked: {
                    page.appController.setDraftName(presetNameEditor.text.trim());
                    if (page.appController.savePresetEdit()) page.presetSaved();
                }
            }
            Button {
                text: "RETURN TO BAND OVERVIEW"
                visible: page.mode === "bandPreset"
                onClicked: page.backRequested()
            }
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
}
