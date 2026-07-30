pragma Singleton

import QtQuick

QtObject {
    readonly property color accent: "#1F6F5F"
    readonly property color accentHover: "#195F52"
    readonly property color accentPressed: "#124B41"
    readonly property color accentSoft: "#DDEBE6"

    readonly property color paper: "#F7F4EC"
    readonly property color surface: "#FCFAF5"
    readonly property color surfaceRaised: "#FFFFFF"
    readonly property color sidebar: "#EFEADF"
    readonly property color border: "#D8D2C6"
    readonly property color ink: "#262A28"
    readonly property color inkSecondary: "#68706C"
    readonly property color focusRing: "#2E8B77"

    readonly property int space1: 4
    readonly property int space2: 8
    readonly property int space3: 12
    readonly property int space4: 16
    readonly property int space6: 24
    readonly property int space8: 32

    readonly property int radiusSmall: 6
    readonly property int radiusMedium: 10
    readonly property int radiusLarge: 14

    readonly property int motionFeedback: 120
    readonly property int motionState: 180
    readonly property int motionSpatial: 240

    readonly property int sidebarWidth: 264
    readonly property int writingMeasure: 760
}
