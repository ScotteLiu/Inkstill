import QtQuick
import QtQuick.Controls
import Inkstill

Button {
    id: control

    property bool prominent: false

    implicitHeight: 36
    leftPadding: InkTheme.space3
    rightPadding: InkTheme.space3
    topPadding: InkTheme.space2
    bottomPadding: InkTheme.space2
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus

    contentItem: Text {
        text: control.text
        color: control.prominent ? "white" : InkTheme.ink
        font: control.font
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: InkTheme.radiusSmall
        color: {
            if (control.prominent) {
                if (control.down) {
                    return InkTheme.accentPressed
                }
                return control.hovered ? InkTheme.accentHover : InkTheme.accent
            }
            if (control.down) {
                return InkTheme.accentSoft
            }
            return control.hovered ? InkTheme.surfaceRaised : "transparent"
        }
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? InkTheme.focusRing : InkTheme.border

        Behavior on color {
            ColorAnimation {
                duration: InkTheme.motionFeedback
            }
        }
    }
}
