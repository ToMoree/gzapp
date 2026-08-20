import QtQuick
import QtQuick.Controls
import QtQuick.Effects

Button {
    id: root

    implicitHeight: 54
    padding: 12
    font.pixelSize: 16
    font.weight: Font.DemiBold

    contentItem: Label {
        text: root.text
        font: root.font
        color: root.enabled ? "#FFFFFF" : AppTheme.textSecondary
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Item {
        RectangularShadow {
            anchors.fill: buttonSurface
            visible: root.enabled
            color: AppTheme.shadow
            opacity: root.down ? AppTheme.cardShadowOpacity : AppTheme.actionShadowOpacity
            offset.y: root.down ? 2 : AppTheme.shadowOffsetY
            radius: AppTheme.radiusMedium
            blur: root.down ? 9 : AppTheme.shadowBlur
            spread: -2
            cached: true
        }

        Rectangle {
            id: buttonSurface

            anchors.fill: parent
            radius: AppTheme.radiusMedium
            color: !root.enabled ? AppTheme.outline : root.down ? AppTheme.primaryDark : AppTheme.primary
            opacity: root.hovered && root.enabled ? 0.92 : 1
        }
    }
}
