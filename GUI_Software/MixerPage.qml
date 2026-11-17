import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Four parallel strips, one shared vertical scroll area. The same live
// AppController/ConfigManager drives both MixerPage and ChannelDetail.
// This screen deliberately has no digital gain or master-volume controls.
Item {
    id: page
    required property var appController

    readonly property var channelColors: ["#E6CA58", "#59A6EC", "#F0A36B", "#68C6A9"]
    readonly property var channelNames: ["GUITAR", "BASS", "VOCALS", "KEYBOARD"]
    readonly property var channels: appController ? appController.channels : []
    readonly property var frequencies: appController ? appController.eqBandFrequenciesHz : []
    readonly property var effects: appController ? appController.mixerEffects : []
    readonly property var savedChannels: appController ? appController.channelPresets : []
    readonly property var savedBands: appController ? appController.bandPresets : []
    property string viewMode: "all"

    function channelAt(index) {
        return index >= 0 && index < channels.length ? channels[index] : null;
    }
    function presetIndex(presets, id) {
        if (!id) return -1;
        for (let i = 0; i < presets.length; ++i)
            if (presets[i].id === id) return i;
        return -1;
    }
    function presetName(presets, id) {
        const idx = presetIndex(presets, id);
        return idx < 0 ? "Custom" : presets[idx].name;
    }
    function frequencyText(hz) {
        return hz >= 1000 ? (hz / 1000) + " kHz" : hz + " Hz";
    }
    function gainText(gain) {
        const n = Number(gain);
        return (n > 0 ? "+" : "") + n.toFixed(1) + " dB";
    }
    function wetPercent(fxConfig) {
        return fxConfig ? Math.round(Number(fxConfig.wetMix) * 100) : 0;
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: "DIGITAL MIXER"
                color: "#FFFFFF"
                font.pixelSize: 21
                font.bold: true
            }
            Label {
                text: "Four-channel processing console"
                color: "#A7B5C9"
                font.pixelSize: 11
            }
            Item { Layout.fillWidth: true }
            Label {
                text: "LIVE SETTINGS · DSP PREVIEW ONLY"
                color: "#FFBF75"
                font.pixelSize: 10
            }
        }

        // Global band presets: selection alone does NOT overwrite any channel.
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 59
            radius: 7
            color: "#192334"
            RowLayout {
                anchors.fill: parent
                anchors.margins: 9
                spacing: 8
                ColumnLayout {
                    Layout.preferredWidth: 146
                    spacing: 2
                    Label {
                        text: "BAND PRESET"
                        color: "#FFFFFF"
                        font.pixelSize: 11
                        font.bold: true
                    }
                    Label {
                        Layout.maximumWidth: 145
                        text: page.appController
                              ? page.presetName(page.savedBands,
                                  page.appController.activeBandPresetId)
                                + (page.appController.bandModified ? " · Modified" : "")
                              : "No backend"
                        color: "#A7B5C9"
                        font.pixelSize: 10
                        elide: Text.ElideRight
                    }
                }
                ComboBox {
                    id: bandSelector
                    Layout.fillWidth: true
                    Layout.preferredHeight: 35
                    model: page.savedBands
                    textRole: "name"
                    valueRole: "id"
                    currentIndex: -1
                    displayText: currentIndex >= 0 ? currentText : "Choose a saved band preset"
                    Component.onCompleted: {
                        if (page.appController)
                            currentIndex = page.presetIndex(page.savedBands,
                                page.appController.activeBandPresetId);
                    }
                }
                Button {
                    text: "APPLY"
                    enabled: page.appController && bandSelector.currentIndex >= 0
                    onClicked: page.appController.loadBandPreset(String(bandSelector.currentValue))
                }
                Button {
                    text: "SAVE AS..."
                    enabled: !!page.appController
                    onClicked: {
                        nameField.text = "";
                        saveBandDialog.open();
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 5
            Label {
                text: "SHOW"
                color: "#A7B5C9"
                font.pixelSize: 11
            }
            Repeater {
                model: [ { key: "all", label: "ALL" },
                         { key: "eq", label: "EQ" },
                         { key: "effects", label: "EFFECTS" } ]
                delegate: Button {
                    required property var modelData
                    text: modelData.label
                    highlighted: page.viewMode === modelData.key
                    onClicked: page.viewMode = modelData.key
                }
            }
            Item { Layout.fillWidth: true }
            Label {
                text: "Scroll down to see more controls ↓"
                color: "#91A2B9"
                font.pixelSize: 10
            }
        }

        // These headers stay visible while the sliders below them scroll.
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: 4
                delegate: Rectangle {
                    id: headerStrip
                    required property int index
                    Layout.fillWidth: true
                    Layout.preferredWidth: 0
                    Layout.preferredHeight: 92
                    radius: 6
                    color: "#1B283B"
                    border.width: 1
                    border.color: page.channelColors[index]

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 7
                        spacing: 4
                        RowLayout {
                            Layout.fillWidth: true
                            Rectangle {
                                Layout.preferredWidth: 11
                                Layout.preferredHeight: 11
                                radius: 2
                                color: page.channelColors[headerStrip.index]
                            }
                            Label {
                                text: "CH " + (headerStrip.index + 1)
                                      + "  " + page.channelNames[headerStrip.index]
                                color: "#FFFFFF"
                                font.bold: true
                                font.pixelSize: 11
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            ComboBox {
                                id: channelSelector
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                Layout.preferredHeight: 30
                                model: page.savedChannels
                                textRole: "name"
                                valueRole: "id"
                                currentIndex: -1
                                displayText: currentIndex >= 0 ? currentText : "Choose preset"
                                Component.onCompleted: {
                                    const c = page.channelAt(headerStrip.index);
                                    if (c)
                                        currentIndex = page.presetIndex(page.savedChannels,
                                            c.sourcePresetId);
                                }
                            }
                            Button {
                                text: "APPLY"
                                font.pixelSize: 9
                                Layout.preferredHeight: 30
                                enabled: page.appController && channelSelector.currentIndex >= 0
                                onClicked: page.appController.loadChannelPreset(
                                    headerStrip.index, String(channelSelector.currentValue))
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: {
                                const c = page.channelAt(headerStrip.index);
                                return c ? page.presetName(page.savedChannels, c.sourcePresetId)
                                     + (c.modified ? " · Modified" : "") : "Unavailable";
                            }
                            color: "#9FB0C4"
                            font.pixelSize: 9
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        // A SINGLE scroll view moves all four strips together. No independent
        // per-channel scrolling, and no separate precision-control panel.
        ScrollView {
            id: mixerScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical.policy: ScrollBar.AsNeeded

            RowLayout {
                width: mixerScroll.availableWidth
                spacing: 6
                Repeater {
                    model: 4
                    delegate: ColumnLayout {
                        id: strip
                        required property int index
                        readonly property var config: page.channelAt(index)
                        readonly property color accent: page.channelColors[index]
                        Layout.fillWidth: true
                        Layout.preferredWidth: 0
                        Layout.alignment: Qt.AlignTop
                        spacing: 8

                        Rectangle {
                            visible: page.viewMode === "all" || page.viewMode === "eq"
                            Layout.fillWidth: true
                            implicitHeight: eqColumn.implicitHeight + 20
                            radius: 7
                            color: "#192334"
                            border.color: "#34465E"

                            ColumnLayout {
                                id: eqColumn
                                anchors.top: parent.top
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.margins: 10
                                spacing: 7
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label {
                                        text: "6-BAND EQ"
                                        color: "#FFFFFF"
                                        font.pixelSize: 11
                                        font.bold: true
                                    }
                                    Item { Layout.fillWidth: true }
                                    Switch {
                                        checked: strip.config ? !!strip.config.eqEnabled : false
                                        enabled: !!strip.config
                                        implicitHeight: 28
                                        onToggled: page.appController.setEqEnabled(strip.index, checked)
                                    }
                                }
                                Repeater {
                                    model: page.frequencies
                                    delegate: ColumnLayout {
                                        id: eqControl
                                        required property int index
                                        required property var modelData
                                        readonly property real gain: strip.config
                                              ? Number(strip.config.eqGainsDb[index]) : 0
                                        Layout.fillWidth: true
                                        spacing: 0
                                        RowLayout {
                                            Layout.fillWidth: true
                                            Label {
                                                text: page.frequencyText(eqControl.modelData)
                                                color: "#A7B5C9"
                                                font.pixelSize: 10
                                            }
                                            Item { Layout.fillWidth: true }
                                            Label {
                                                text: page.gainText(eqControl.gain)
                                                color: strip.accent
                                                font.pixelSize: 10
                                                font.bold: true
                                            }
                                        }
                                        Slider {
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: 28
                                            from: -12
                                            to: 12
                                            stepSize: 0.5
                                            snapMode: Slider.SnapAlways
                                            value: eqControl.gain
                                            enabled: !!strip.config && strip.config.eqEnabled
                                            onMoved: {
                                                if (Math.abs(value - eqControl.gain) > 0.001)
                                                    page.appController.setEqGain(strip.index,
                                                        eqControl.index, value);
                                            }
                                        }
                                    }
                                }
                                Button {
                                    Layout.fillWidth: true
                                    text: "FLAT EQ"
                                    enabled: !!strip.config
                                    onClicked: page.appController.resetEq(strip.index)
                                }
                            }
                        }

                        Rectangle {
                            visible: page.viewMode === "all" || page.viewMode === "effects"
                            Layout.fillWidth: true
                            implicitHeight: effectsColumn.implicitHeight + 20
                            radius: 7
                            color: "#192334"
                            border.color: "#34465E"

                            ColumnLayout {
                                id: effectsColumn
                                anchors.top: parent.top
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.margins: 10
                                spacing: 8
                                Label {
                                    text: "EFFECTS"
                                    color: "#FFFFFF"
                                    font.pixelSize: 11
                                    font.bold: true
                                }
                                // Dynamic model. More entries render more effect
                                // rows with no MixerPage layout changes required.
                                Repeater {
                                    model: page.effects
                                    delegate: ColumnLayout {
                                        id: effectControl
                                        required property var modelData
                                        readonly property string effectKey: String(modelData.key)
                                        readonly property var fx: strip.config
                                            ? strip.config[effectKey] : null
                                        readonly property int percentage: page.wetPercent(fx)
                                        Layout.fillWidth: true
                                        spacing: 0

                                        RowLayout {
                                            Layout.fillWidth: true
                                            Label {
                                                text: effectControl.modelData.label
                                                color: "#FFFFFF"
                                                font.pixelSize: 10
                                                font.bold: true
                                            }
                                            Item { Layout.fillWidth: true }
                                            Switch {
                                                checked: effectControl.fx
                                                   ? !!effectControl.fx.enabled : false
                                                enabled: !!effectControl.fx
                                                implicitHeight: 28
                                                onToggled: page.appController.setEffectEnabled(
                                                    strip.index, effectControl.effectKey, checked)
                                            }
                                        }
                                        RowLayout {
                                            Layout.fillWidth: true
                                            Label {
                                                text: effectControl.modelData.controlLabel
                                                color: "#A7B5C9"
                                                font.pixelSize: 9
                                            }
                                            Item { Layout.fillWidth: true }
                                            Label {
                                                text: effectControl.percentage + "%"
                                                color: strip.accent
                                                font.pixelSize: 10
                                                font.bold: true
                                            }
                                        }
                                        Slider {
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: 28
                                            from: 0
                                            to: 100
                                            stepSize: 1
                                            snapMode: Slider.SnapAlways
                                            value: effectControl.percentage
                                            enabled: !!effectControl.fx && effectControl.fx.enabled
                                            onMoved: {
                                                if (Math.abs(value - effectControl.percentage) >= 1)
                                                    page.appController.setEffectWetMix(
                                                        strip.index, effectControl.effectKey,
                                                        value / 100.0);
                                            }
                                        }
                                    }
                                }
                                Label {
                                    visible: page.effects.length === 0
                                    text: "No effects configured"
                                    color: "#A7B5C9"
                                    font.pixelSize: 10
                                }
                            }
                        }
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            visible: !!page.appController && page.appController.errorMessage !== ""
            text: page.appController ? page.appController.errorMessage : ""
            color: "#FFBF75"
            font.pixelSize: 11
            elide: Text.ElideRight
        }
    }

    Dialog {
        id: saveBandDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(420, page.width - 45)
        modal: true
        title: "Save Current Mix as Band Preset"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: {
            if (page.appController && nameField.text.trim().length > 0)
                page.appController.saveBandPreset(nameField.text.trim());
        }
        ColumnLayout {
            width: parent.width
            spacing: 9
            Label {
                Layout.fillWidth: true
                text: "Save all four live EQ and effect configurations together."
                wrapMode: Text.WordWrap
            }
            TextField {
                id: nameField
                Layout.fillWidth: true
                placeholderText: "Band preset name"
                maximumLength: 80
            }
            Label {
                Layout.fillWidth: true
                text: "This creates a new saved preset; it does not overwrite an existing one."
                wrapMode: Text.WordWrap
                font.pixelSize: 11
            }
        }
    }
}
