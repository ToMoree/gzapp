import QtQuick
import QtQuick.Controls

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

    background: Rectangle {
        radius: AppTheme.radiusMedium
        color: !root.enabled ? AppTheme.outline : root.down ? AppTheme.primaryDark : AppTheme.primary
        opacity: root.hovered && root.enabled ? 0.92 : 1
    }
}
