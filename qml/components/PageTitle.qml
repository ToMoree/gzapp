import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id: root

    property string title
    property string subtitle
    property bool showBack: true
    signal backRequested

    spacing: AppTheme.spaceMedium

    SoftButton {
        visible: root.showBack
        text: qsTr("返回")
        implicitWidth: 88
        implicitHeight: 44
        onClicked: root.backRequested()
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 4

        Label {
            Layout.fillWidth: true
            text: root.title
            font.pixelSize: 25
            font.weight: Font.DemiBold
            color: AppTheme.textPrimary
            elide: Text.ElideRight
        }

        Label {
            Layout.fillWidth: true
            visible: root.subtitle.length > 0
            text: root.subtitle
            color: AppTheme.textSecondary
            elide: Text.ElideRight
        }
    }
}
