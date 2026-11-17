import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: homePage

    // Signals sent to Main.qml when a menu is selected.
    signal channelsRequested()
    signal mixerRequested()
    signal presetsRequested()

    Rectangle {
        anchors.fill: parent
        color: "#101722"
    }

    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: pageLayout.implicitHeight + 48
        clip: true

        ColumnLayout {
            id: pageLayout

            x: 24
            y: 24
            width: parent.width - 48
            spacing: 24

            // Home screen title
            ColumnLayout {
                spacing: 6

                Label {
                    text: "MAIN MENU"
                    color: "#FFFFFF"
                    font.pixelSize: 28
                    font.bold: true
                }

                Label {
                    text: "Select a control interface"
                    color: "#A7B5C9"
                    font.pixelSize: 15
                }
            }

            // Main navigation tiles
            GridLayout {
                Layout.fillWidth: true
                columns: homePage.width >= 850 ? 3 : 1
                columnSpacing: 16
                rowSpacing: 16

                Repeater {
                    model: [
                        {
                            title: "CHANNELS",
                            description: "View all four inputs and open individual channel controls.",
                            detail: "CH 1  •  CH 2  •  CH 3  •  CH 4",
                            accent: "#69A9F5",
                            destination: "channels"
                        },
                        {
                            title: "MIXER",
                            description: "Quick adjustments for digital EQ, chorus, delay and reverb.",
                            detail: "DIGITAL EFFECTS",
                            accent: "#69D0B0",
                            destination: "mixer"
                        },
                        {
                            title: "PRESETS",
                            description: "View saved configurations and manage your preset library.",
                            detail: "VIEW  •  ADD  •  DELETE",
                            accent: "#D3A2F2",
                            destination: "presets"
                        }
                    ]

                    delegate: Button {
                        id: menuButton

                        required property var modelData

                        Layout.fillWidth: true
                        Layout.preferredWidth: 240
                        Layout.preferredHeight: 220

                        padding: 20

                        onClicked: {
                            if (modelData.destination === "channels") {
                                homePage.channelsRequested()
                            } else if (modelData.destination === "mixer") {
                                homePage.mixerRequested()
                            } else if (modelData.destination === "presets") {
                                homePage.presetsRequested()
                            }
                        }

                        background: Rectangle {
                            radius: 14

                            color: menuButton.down
                                   ? "#314762"
                                   : menuButton.hovered
                                     ? "#293B52"
                                     : "#202E42"

                            border.color: menuButton.modelData.accent
                            border.width: 1
                        }

                        contentItem: ColumnLayout {
                            spacing: 12

                            Rectangle {
                                Layout.preferredWidth: 44
                                Layout.preferredHeight: 5
                                radius: 3
                                color: menuButton.modelData.accent
                            }

                            Label {
                                text: menuButton.modelData.title
                                color: "#FFFFFF"
                                font.pixelSize: 22
                                font.bold: true
                            }

                            Label {
                                text: menuButton.modelData.description
                                color: "#BBC9DB"
                                font.pixelSize: 14
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }

                            Item {
                                Layout.fillHeight: true
                            }

                            Label {
                                text: menuButton.modelData.detail
                                color: menuButton.modelData.accent
                                font.pixelSize: 11
                                font.bold: true
                            }
                        }
                    }
                }
            }

            // Information panel
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 92

                radius: 12
                color: "#192638"
                border.color: "#314158"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 8

                    Label {
                        text: "SYSTEM CONTROL CONFIGURATION"
                        color: "#FFFFFF"
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Label {
                        Layout.fillWidth: true

                        text: "Input gain and master volume use physical hardware controls. This touchscreen manages digital audio effects and presets."

                        color: "#A7B5C9"
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
}
