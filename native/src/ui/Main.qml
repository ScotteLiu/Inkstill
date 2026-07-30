pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Inkstill

ApplicationWindow {
    id: window

    property string viewMode: "edit"
    property bool sidebarExpanded: true
    property int editorFontSize: 18
    property url pendingOpenUrl: ""

    width: 1240
    height: 780
    minimumWidth: 760
    minimumHeight: 520
    visible: true
    title: documentController.displayName + " — Inkstill"
    color: InkTheme.paper

    function zoomBy(delta) {
        editorFontSize = Math.max(13, Math.min(30, editorFontSize + delta))
    }

    function openStartupFile(fileUrl) {
        requestOpen(fileUrl)
    }

    function requestOpen(fileUrl) {
        if (!documentController.dirty) {
            documentController.openUrl(fileUrl)
            return
        }
        pendingOpenUrl = fileUrl
        discardDialog.open()
    }

    Shortcut {
        sequence: StandardKey.ZoomIn
        context: Qt.ApplicationShortcut
        onActivated: window.zoomBy(1)
    }

    Shortcut {
        sequence: "Ctrl+="
        context: Qt.ApplicationShortcut
        onActivated: window.zoomBy(1)
    }

    Shortcut {
        sequence: StandardKey.ZoomOut
        context: Qt.ApplicationShortcut
        onActivated: window.zoomBy(-1)
    }

    Shortcut {
        sequence: "Ctrl+0"
        context: Qt.ApplicationShortcut
        onActivated: window.editorFontSize = 18
    }

    Shortcut {
        sequence: "Ctrl+Shift+B"
        context: Qt.ApplicationShortcut
        onActivated: window.sidebarExpanded = !window.sidebarExpanded
    }

    Shortcut {
        sequence: "Ctrl+1"
        context: Qt.ApplicationShortcut
        onActivated: window.viewMode = "edit"
    }

    Shortcut {
        sequence: "Ctrl+2"
        context: Qt.ApplicationShortcut
        onActivated: window.viewMode = "split"
    }

    Shortcut {
        sequence: "Ctrl+3"
        context: Qt.ApplicationShortcut
        onActivated: window.viewMode = "read"
    }

    DocumentController {
        id: documentController
        objectName: "documentController"
        previewEnabled: window.viewMode !== "edit"
    }

    WorkspaceController {
        id: workspaceController
    }

    FolderDialog {
        id: folderDialog
        title: qsTr("Open workspace")
        onAccepted: workspaceController.openFolder(selectedFolder)
    }

    FileDialog {
        id: openDialog
        title: qsTr("Open Markdown")
        nameFilters: [
            qsTr("Markdown files (*.md *.markdown *.mdown *.mkd)"),
            qsTr("Text files (*.txt)"),
            qsTr("All files (*)")
        ]
        fileMode: FileDialog.OpenFile
        onAccepted: window.requestOpen(selectedFile)
    }

    MessageDialog {
        id: discardDialog
        title: qsTr("Unsaved changes")
        text: qsTr("Open another file and discard the changes in this document?")
        buttons: MessageDialog.Discard | MessageDialog.Cancel
        onButtonClicked: function(button, role) {
            if (role === DialogButtonBox.DestructiveRole) {
                documentController.openUrl(window.pendingOpenUrl)
            }
            window.pendingOpenUrl = ""
        }
    }

    FileDialog {
        id: saveDialog
        title: qsTr("Save Markdown")
        nameFilters: [qsTr("Markdown files (*.md)"), qsTr("All files (*)")]
        fileMode: FileDialog.SaveFile
        defaultSuffix: "md"
        onAccepted: documentController.saveAs(selectedFile)
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            id: sidebar

            Layout.preferredWidth: window.sidebarExpanded ? InkTheme.sidebarWidth : 64
            Layout.fillHeight: true
            color: InkTheme.sidebar

            Behavior on Layout.preferredWidth {
                NumberAnimation {
                    duration: InkTheme.motionSpatial
                    easing.type: Easing.OutCubic
                }
            }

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
                        visible: window.sidebarExpanded
                        text: qsTr("Inkstill")
                        color: InkTheme.ink
                        font.pixelSize: 18
                        font.weight: Font.DemiBold
                    }

                    InkButton {
                        text: window.sidebarExpanded ? "‹" : "›"
                        Accessible.name: window.sidebarExpanded
                            ? qsTr("Collapse sidebar")
                            : qsTr("Expand sidebar")
                        ToolTip.text: Accessible.name + "  Ctrl+Shift+B"
                        ToolTip.visible: hovered
                        onClicked: window.sidebarExpanded = !window.sidebarExpanded
                    }
                }

                InkButton {
                    Layout.fillWidth: true
                    visible: window.sidebarExpanded
                    text: qsTr("Open folder")
                    onClicked: folderDialog.open()
                }

                InkButton {
                    Layout.fillWidth: true
                    visible: window.sidebarExpanded
                    text: qsTr("Open file")
                    onClicked: openDialog.open()
                }

                Rectangle {
                    Layout.fillWidth: true
                    visible: window.sidebarExpanded
                    implicitHeight: 1
                    color: InkTheme.border
                }

                Text {
                    visible: window.sidebarExpanded
                    text: qsTr("WORKSPACE")
                    color: InkTheme.inkSecondary
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0.8
                }

                Label {
                    Layout.fillWidth: true
                    visible: window.sidebarExpanded
                    text: workspaceController.workspaceName
                    color: InkTheme.inkSecondary
                    wrapMode: Text.WordWrap
                }

                TextField {
                    Layout.fillWidth: true
                    visible: window.sidebarExpanded && workspaceController.fileCount > 0
                    placeholderText: qsTr("Filter files…")
                    onTextChanged: workspaceController.setFilter(text)
                    Accessible.name: qsTr("Filter workspace files")
                }

                BusyIndicator {
                    Layout.alignment: Qt.AlignHCenter
                    visible: window.sidebarExpanded && workspaceController.scanning
                    running: visible
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: window.sidebarExpanded && !workspaceController.scanning
                    clip: true
                    spacing: InkTheme.space1
                    model: workspaceController.fileModel

                    delegate: ItemDelegate {
                        required property string name
                        required property string relativePath
                        required property url fileUrl

                        width: ListView.view.width
                        text: name
                        ToolTip.text: relativePath
                        ToolTip.visible: hovered
                        onClicked: window.requestOpen(fileUrl)
                        Accessible.description: relativePath
                    }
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
                        text: documentController.displayName + (documentController.dirty ? "  •" : "")
                        color: InkTheme.ink
                        font.pixelSize: 14
                        font.weight: Font.Medium
                    }

                    InkButton {
                        text: qsTr("Edit")
                        prominent: window.viewMode === "edit"
                        onClicked: window.viewMode = "edit"
                    }

                    InkButton {
                        text: qsTr("Split")
                        prominent: window.viewMode === "split"
                        onClicked: window.viewMode = "split"
                    }

                    InkButton {
                        text: qsTr("Read")
                        prominent: window.viewMode === "read"
                        onClicked: window.viewMode = "read"
                    }

                    InkButton {
                        text: qsTr("Save")
                        prominent: true
                        onClicked: {
                            if (documentController.hasFilePath) {
                                documentController.save()
                            } else {
                                saveDialog.open()
                            }
                        }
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

                RowLayout {
                    anchors.fill: parent
                    spacing: 0

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumWidth: window.viewMode === "read" ? 0 : 280
                        visible: window.viewMode !== "read"
                        color: InkTheme.surface

                        TextArea {
                            id: editor

                            width: Math.min(parent.width - InkTheme.space8 * 2, InkTheme.writingMeasure)
                            height: parent.height
                            anchors.horizontalCenter: parent.horizontalCenter
                            leftPadding: InkTheme.space8
                            rightPadding: InkTheme.space8
                            topPadding: InkTheme.space8
                            bottomPadding: InkTheme.space8
                            text: qsTr("# A quieter place to write\n\nThe native Inkstill foundation is ready for its editor engine.")
                            color: InkTheme.ink
                            placeholderText: qsTr("Start writing…")
                            wrapMode: TextEdit.Wrap
                            selectByMouse: true
                            persistentSelection: true
                            font.pixelSize: window.editorFontSize
                            background: null

                            Component.onCompleted: documentController.attachDocument(textDocument)
                        }
                    }

                    Rectangle {
                        Layout.preferredWidth: window.viewMode === "split" ? 1 : 0
                        Layout.fillHeight: true
                        visible: window.viewMode === "split"
                        color: InkTheme.border
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumWidth: window.viewMode === "edit" ? 0 : 280
                        visible: window.viewMode !== "edit"
                        color: InkTheme.paper

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 0

                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: previewNoticeText.implicitHeight + InkTheme.space3 * 2
                                visible: documentController.previewNotice.length > 0
                                color: InkTheme.sidebar

                                Text {
                                    id: previewNoticeText

                                    anchors.fill: parent
                                    anchors.margins: InkTheme.space3
                                    text: documentController.previewNotice
                                    color: InkTheme.inkSecondary
                                    font.pixelSize: 12
                                    wrapMode: Text.Wrap
                                }
                            }

                            ScrollView {
                                id: previewScroll

                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                contentWidth: availableWidth
                                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

                                Item {
                                    width: previewScroll.availableWidth
                                    implicitHeight: previewText.implicitHeight

                                    Text {
                                        id: previewText

                                        width: Math.max(
                                            1,
                                            Math.min(
                                                parent.width - InkTheme.space8 * 2,
                                                InkTheme.writingMeasure))
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        topPadding: InkTheme.space8
                                        bottomPadding: InkTheme.space8
                                        text: documentController.previewHtml
                                        textFormat: Text.RichText
                                        color: InkTheme.ink
                                        font.pixelSize: Math.max(13, window.editorFontSize - 1)
                                        wrapMode: Text.Wrap
                                        onLinkActivated: function(link) {
                                            documentController.inspectExternalLink(link)
                                        }
                                    }
                                }
                            }
                        }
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
                        text: documentController.statusMessage.length > 0
                            ? documentController.statusMessage
                            : qsTr("Native foundation")
                        color: InkTheme.inkSecondary
                        font.pixelSize: 11
                    }

                    Text {
                        text: qsTr("UTF-8  ·  %1  ·  %2 words  ·  %3 characters")
                            .arg(documentController.lineEndingLabel)
                            .arg(documentController.wordCount)
                            .arg(documentController.characterCount)
                        color: InkTheme.inkSecondary
                        font.pixelSize: 11
                    }

                    Text {
                        text: qsTr("%1%").arg(Math.round(window.editorFontSize / 18 * 100))
                        color: InkTheme.inkSecondary
                        font.pixelSize: 11
                    }
                }
            }
        }
    }
}
