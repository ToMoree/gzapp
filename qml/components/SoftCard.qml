import QtQuick
import QtQuick.Controls
import QtQuick.Effects

Frame {
    id: root

    property color fillColor: AppTheme.surface
    property color outlineColor: AppTheme.outline
    property int cornerRadius: AppTheme.radiusLarge
    property bool elevated: false
    property real shadowOpacity: AppTheme.cardShadowOpacity

    padding: AppTheme.spaceLarge

    background: Item {
        RectangularShadow {
            anchors.fill: cardSurface
            visible: root.elevated
            color: AppTheme.shadow
            opacity: root.shadowOpacity
            offset.x: 0
            offset.y: AppTheme.shadowOffsetY
            radius: root.cornerRadius
            blur: AppTheme.shadowBlur
            spread: -2
            cached: true
        }

        Rectangle {
            id: cardSurface

            anchors.fill: parent
            color: root.fillColor
            radius: root.cornerRadius
            border.width: 1
            border.color: root.outlineColor
        }
    }
}
