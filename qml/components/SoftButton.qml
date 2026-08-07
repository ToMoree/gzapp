import QtQuick
import QtQuick.Controls

Button {
    id: root

    property bool destructive: false

    implicitHeight: 48
    padding: 14
    font.pixelSize: 15
    font.weight: Font.DemiBold

    contentItem: Label {
        text: root.text
        font: root.font
        color: {
            if (!root.enabled)
                return AppTheme.textSecondary;
            if (root.destructive)
                return AppTheme.danger;
            return AppTheme.textPrimary;
        }
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: AppTheme.radiusMedium
        color: root.down ? AppTheme.surfaceAccent : AppTheme.surface
        border.width: 1
        border.color: root.destructive ? "#E9C5BF" : AppTheme.outline
        opacity: root.enabled ? 1 : 0.55
    }
}
