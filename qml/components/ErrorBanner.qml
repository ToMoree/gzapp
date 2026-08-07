import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

SoftCard {
    id: root

    property string message
    signal dismissed

    visible: message.length > 0
    fillColor: AppTheme.dangerSurface
    outlineColor: "#E9C5BF"
    cornerRadius: AppTheme.radiusMedium
    padding: AppTheme.spaceMedium

    RowLayout {
        anchors.fill: parent

        Label {
            Layout.fillWidth: true
            text: root.message
            wrapMode: Text.WordWrap
            color: AppTheme.danger
        }

        SoftButton {
            text: qsTr("关闭")
            destructive: true
            implicitHeight: 40
            onClicked: root.dismissed()
        }
    }
}
