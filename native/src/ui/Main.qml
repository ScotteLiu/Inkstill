import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Inkstill

ApplicationWindow {
    id: window

    width: 1240
    height: 780
    minimumWidth: 760
    minimumHeight: 520
    visible: true
    title: qsTr("Inkstill Native")
    color: InkTheme.paper

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.preferredWidth: InkTheme.sidebarWidth
            Layout.fillHeight: true
            color: InkTheme.sidebar

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: InkTheme.space4
                spacing: InkTheme.space3

                RowLayout {
                    Layout.fillWidth: true
                    spacing: InkTheme.space2

                    Rectangle {
                        implicitWidth: 32
                        implicitHeight: 32
                        radius: InkTheme.radiusMedium
                        color: InkTheme.accent

                        Text {
                            anchors.centerIn: parent
                            text: "I"
                            color: "white"
                            font.bold: true
                            font.pixelSize: 17
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Inkstill")
                        color: InkTheme.ink
                        font.pixelSize: 18
                        font.weight: Font.DemiBold
                    }
                }

                InkButton {
                    Layout.fillWidth: true
                    text: qsTr("Open folder")
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 1
                    color: InkTheme.border
                }

                Text {
                    text: qsTr("WORKSPACE")
                    color: InkTheme.inkSecondary
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0.8
                }

                Label {
                    Layout.fillWidth: true
                    text: qsTr("No folder open")
                    color: InkTheme.inkSecondary
                    wrapMode: Text.WordWrap
                }

                Item {
                    Layout.fillHeight: true
                }
            }
        }

        Rectangle {
            Layout.preferredWidth: 1
            Layout.fillHeight: true
            color: InkTheme.border
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 56
                color: InkTheme.surface

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: InkTheme.space4
                    anchors.rightMargin: InkTheme.space4
                    spacing: InkTheme.space2

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Untitled.md")
                        color: InkTheme.ink
                        font.pixelSize: 14
                        font.weight: Font.Medium
                    }

                    InkButton {
                        text: qsTr("Edit")
                    }

                    InkButton {
                        text: qsTr("Split")
                    }

                    InkButton {
                        text: qsTr("Save")
                        prominent: true
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: InkTheme.border
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                Rectangle {
                    width: Math.min(parent.width - InkTheme.space8 * 2, InkTheme.writingMeasure)
                    height: parent.height
                    anchors.horizontalCenter: parent.horizontalCenter
                    color: InkTheme.surface

                    TextArea {
                        anchors.fill: parent
                        anchors.margins: InkTheme.space8
                        text: qsTr("# A quieter place to write\n\nThe native Inkstill foundation is ready for its editor engine.")
                        color: InkTheme.ink
                        placeholderText: qsTr("Start writing…")
                        wrapMode: TextEdit.Wrap
                        selectByMouse: true
                        persistentSelection: true
                        font.pixelSize: 18
                        background: null
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 30
                color: InkTheme.surface

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: InkTheme.space3
                    anchors.rightMargin: InkTheme.space3

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Native foundation")
                        color: InkTheme.inkSecondary
                        font.pixelSize: 11
                    }

                    Text {
                        text: qsTr("UTF-8  ·  LF  ·  0 words")
                        color: InkTheme.inkSecondary
                        font.pixelSize: 11
                    }
                }
            }
        }
    }
}
