pragma Singleton

import QtQuick

QtObject {
    readonly property color canvas: "#F7F6F1"//"#F4F6F1"
    readonly property color surface: "#FFFEFA"
    readonly property color surfaceMuted: "#F6F7F2"
    readonly property color surfaceAccent: "#F1F6E9"
    readonly property color primary: "#98B56A"
    readonly property color primaryDark: "#566c35"//"#667B48"
    readonly property color warmAccent: "#D98B5F"
    readonly property color textPrimary: "#292B28"
    readonly property color textSecondary: "#7B8077"
    readonly property color outline: "#E4E8DE"
    readonly property color danger: "#B65D52"
    readonly property color dangerSurface: "#FFF1EE"
    readonly property color warning: "#987126"
    readonly property color warningSurface: "#FFF8E8"
    readonly property color shadow: "#26301F"
    readonly property real cardShadowOpacity: 0.10
    readonly property real actionShadowOpacity: 0.16
    readonly property int shadowOffsetY: 4
    readonly property int shadowBlur: 16

    readonly property int radiusSmall: 12
    readonly property int radiusMedium: 18
    readonly property int radiusLarge: 26
    readonly property int radiusPill: 999

    readonly property int spaceSmall: 8
    readonly property int spaceMedium: 14
    readonly property int spaceLarge: 20
    readonly property int spaceXLarge: 28
}
