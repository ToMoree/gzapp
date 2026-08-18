import QtQuick
import QtQuick.Controls

Button {
    id: root

    property url iconSource
    property bool selected: false

    implicitWidth: 72
    implicitHeight: 60
    padding: 0
    flat: true
    hoverEnabled: true

    contentItem: Column {
        spacing: 3
        anchors.centerIn: parent

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 23
            height: 23
            source: root.iconSource
            opacity: root.selected ? 1 : 0.62
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.text
            color: root.selected ? AppTheme.primaryDark : AppTheme.textSecondary
            font.pixelSize: 12
            font.weight: root.selected ? Font.DemiBold : Font.Normal
        }
    }

    background: Rectangle {
        color: root.down ? AppTheme.surfaceAccent : "transparent"
        radius: AppTheme.radiusMedium
        Rectangle {
            anchors.top: parent.top
            anchors.horizontalCenter: parent.horizontalCenter
            width: 38
            height: 3
            radius: 2
            color: AppTheme.primary
            visible: root.selected
        }
    }
}
