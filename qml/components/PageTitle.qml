import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id: root

    property string title
    property string subtitle
    property bool showBack: true
    signal backRequested

    spacing: 12

    ToolButton {
        visible: root.showBack
        text: qsTr("返回")
        onClicked: root.backRequested()
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2

        Label {
            Layout.fillWidth: true
            text: root.title
            font.pixelSize: 22
            font.bold: true
            elide: Text.ElideRight
        }

        Label {
            Layout.fillWidth: true
            visible: root.subtitle.length > 0
            text: root.subtitle
            opacity: 0.65
            elide: Text.ElideRight
        }
    }
}
