import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root

    property string message
    property string confirmText: qsTr("确认")
    signal acceptedAction
    signal rejectedAction

    anchors.centerIn: parent
    width: Math.min(360, parent.width - AppTheme.spaceLarge * 2)
    modal: true
    padding: AppTheme.spaceLarge
    title: qsTr("请确认")
    onAccepted: root.acceptedAction()
    onRejected: root.rejectedAction()

    background: Rectangle {
        color: AppTheme.surface
        radius: AppTheme.radiusLarge
        border.color: AppTheme.outline
    }

    contentItem: Label {
        width: root.availableWidth
        text: root.message
        wrapMode: Text.WordWrap
        color: AppTheme.textPrimary
    }

    footer: Item {
        implicitHeight: 72

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: AppTheme.spaceLarge
            anchors.rightMargin: AppTheme.spaceLarge
            anchors.bottomMargin: AppTheme.spaceMedium
            spacing: AppTheme.spaceSmall

            SoftButton {
                Layout.fillWidth: true
                text: qsTr("取消")
                onClicked: root.reject()
            }

            PrimaryButton {
                Layout.fillWidth: true
                text: root.confirmText
                onClicked: root.accept()
            }
        }
    }
}
