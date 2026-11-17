import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    visible: true
    width: 1000
    height: 620
    minimumWidth: 600
    minimumHeight: 450

    title: "Band in a Box"
    color: "#101722"

    // Injected from main.cpp. Retain existing ChannelController support.
    property var channelController: null
    property var appController: null

    property string currentPage: "home"
    property int selectedChannelIndex: 0

    function goHome() {
        if (window.currentPage === "presetChannelDetail"
                || window.currentPage === "presetBandDetail"
                || window.currentPage === "presetBandChannel")
            window.appController.cancelPresetEdit();
        window.currentPage = "home";
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 78
            color: "#192334"

            RowLayout {
                anchors.fill: parent
                anchors.margins: 18
                spacing: 18

                Button {
                    text: "‹ HOME"
                    visible: window.currentPage !== "home"
                    onClicked: window.goHome()
                }

                ColumnLayout {
                    spacing: 2
                    Label {
                        text: "BAND IN A BOX"
                        color: "#FFFFFF"
                        font.pixelSize: 22
                        font.bold: true
                    }
                    Label {
                        text: "Digital Audio Control System"
                        color: "#A7B5C9"
                        font.pixelSize: 12
                    }
                }
                Item { Layout.fillWidth: true }
                Label {
                    text: window.appController ? "BACKEND READY" : "BACKEND UNAVAILABLE"
                    color: window.appController ? "#94D9AD" : "#FFBF75"
                    font.pixelSize: 12
                    font.bold: true
                }
            }
        }

        Loader {
            id: pageLoader
            Layout.fillWidth: true
            Layout.fillHeight: true
            sourceComponent: window.currentPage === "home" ? homeComponent
                             : window.currentPage === "channels" ? channelsComponent
                             : window.currentPage === "channelDetail" ? channelDetailComponent
                             : window.currentPage === "mixer" ? mixerComponent
                             : window.currentPage === "presets" ? presetsComponent
                             : window.currentPage === "presetChannelDetail" ? presetChannelComponent
                             : window.currentPage === "presetBandDetail" ? presetBandComponent
                             : window.currentPage === "presetBandChannel" ? presetBandChannelComponent
                             : placeholderComponent
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            color: "#192334"
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 18
                anchors.rightMargin: 18
                Label {
                    text: "DSP: NOT CONNECTED"
                    color: "#FFBF75"
                    font.pixelSize: 11
                }
                Item { Layout.fillWidth: true }
                Label {
                    text: "Band in a Box | GUI Prototype"
                    color: "#91A2B9"
                    font.pixelSize: 11
                }
            }
        }
    }

    Component {
        id: homeComponent
        HomePage {
            onChannelsRequested: window.currentPage = "channels"
            onMixerRequested: window.currentPage = "mixer"
            onPresetsRequested: window.currentPage = "presets"
        }
    }

    Component {
        id: channelsComponent
        ChannelsPage {
            appController: window.appController
            onChannelSelected: function(index) {
                window.selectedChannelIndex = index;
                window.currentPage = "channelDetail";
            }
        }
    }

    Component {
        id: channelDetailComponent
        ChannelDetail {
            appController: window.appController
            channelIndex: window.selectedChannelIndex
            onBackRequested: window.currentPage = "channels"
        }
    }

    // The Mixer edits the same live configuration as the Channels page.
    Component {
        id: mixerComponent
        MixerPage {
            appController: window.appController
        }
    }

    // Presets are stored in the existing C++ PresetManager, not in QML.
    Component {
        id: presetsComponent
        PresetsPage {
            appController: window.appController
            onChannelPresetRequested: function(id) {
                if (window.appController.beginChannelPresetEdit(id))
                    window.currentPage = "presetChannelDetail";
            }
            onBandPresetCreateRequested: {
                if (window.appController.beginNewBandPreset("Band Preset"))
                    window.currentPage = "presetBandDetail";
            }
            onBandPresetRequested: function(id) {
                if (window.appController.beginBandPresetEdit(id))
                    window.currentPage = "presetBandDetail";
            }
        }
    }

    Component {
        id: presetChannelComponent
        ChannelDetail {
            appController: window.appController
            channelIndex: 0
            mode: "channelPreset"
            onBackRequested: {
                window.appController.cancelPresetEdit();
                window.currentPage = "presets";
            }
            onPresetSaved: window.currentPage = "presets"
        }
    }

    Component {
        id: presetBandComponent
        BandPresetDetail {
            appController: window.appController
            onChannelRequested: function(index) {
                window.selectedChannelIndex = index;
                window.currentPage = "presetBandChannel";
            }
            onCancelRequested: {
                window.appController.cancelPresetEdit();
                window.currentPage = "presets";
            }
            onPresetSaved: window.currentPage = "presets"
        }
    }

    Component {
        id: presetBandChannelComponent
        ChannelDetail {
            appController: window.appController
            mode: "bandPreset"
            channelIndex: window.selectedChannelIndex
            onBackRequested: window.currentPage = "presetBandDetail"
        }
    }

    // Fallback for any page that has not been registered.
    Component {
        id: placeholderComponent
        Item {
            ColumnLayout {
                anchors.centerIn: parent
                spacing: 20
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: "PAGE NOT FOUND"
                    color: "#FFFFFF"
                    font.pixelSize: 28
                    font.bold: true
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: "This screen will be developed next."
                    color: "#A7B5C9"
                    font.pixelSize: 16
                }
                Button {
                    Layout.alignment: Qt.AlignHCenter
                    text: "Return to Home"
                    onClicked: window.goHome()
                }
            }
        }
    }
}
