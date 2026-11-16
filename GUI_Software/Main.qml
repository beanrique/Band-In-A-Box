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

    // Retained for compatibility with our existing C++ setup.
    // No backend functionality is used in this GUI demo.
    property var channelController: null

    // Determines which screen is displayed.
    property string currentPage: "home"

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Persistent application header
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

                    onClicked: {
                        window.currentPage = "home"
                    }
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

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "FRONTEND DEMO"
                    color: "#9AC7FF"
                    font.pixelSize: 12
                    font.bold: true
                }
            }
        }

        // Active page container
        Loader {
            id: pageLoader
            Layout.fillWidth: true
            Layout.fillHeight: true

            sourceComponent: window.currentPage === "home"
                             ? homeComponent
                             : placeholderComponent
        }

        // Persistent system footer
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

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Band in a Box | GUI Prototype"
                    color: "#91A2B9"
                    font.pixelSize: 11
                }
            }
        }
    }

    // Home screen
    Component {
        id: homeComponent

        HomePage {
            onChannelsRequested: {
                window.currentPage = "channels"
            }

            onMixerRequested: {
                window.currentPage = "mixer"
            }

            onPresetsRequested: {
                window.currentPage = "presets"
            }
        }
    }

    // Temporary destination screens
    Component {
        id: placeholderComponent

        Item {
            ColumnLayout {
                anchors.centerIn: parent
                spacing: 20

                Label {
                    Layout.alignment: Qt.AlignHCenter

                    text: window.currentPage === "channels"
                          ? "CHANNEL OVERVIEW"
                          : window.currentPage === "mixer"
                            ? "DIGITAL MIXER"
                            : "PRESET LIBRARY"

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

                    onClicked: {
                        window.currentPage = "home"
                    }
                }
            }
        }
    }
}
