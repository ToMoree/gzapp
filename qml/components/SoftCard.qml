import QtQuick
import QtQuick.Controls

Frame {
    id: root

    property color fillColor: AppTheme.surface
    property color outlineColor: AppTheme.outline
    property int cornerRadius: AppTheme.radiusLarge

    padding: AppTheme.spaceLarge

    background: Rectangle {
        color: root.fillColor
        radius: root.cornerRadius
        border.width: 1
        border.color: root.outlineColor
    }
}
