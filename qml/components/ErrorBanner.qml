import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Frame {
    id: root

    property string message
    signal dismissed

    visible: message.length > 0
    background: Rectangle {
        color: "#fff0ee"
        radius: 8
        border.color: "#d46a5f"
    }

    RowLayout {
        anchors.fill: parent

        Label {
            Layout.fillWidth: true
            text: root.message
            wrapMode: Text.WordWrap
            color: "#8f2d25"
        }

        ToolButton {
            text: qsTr("关闭")
            onClicked: root.dismissed()
        }
    }
}
