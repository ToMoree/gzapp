import QtQuick
import QtQuick.Controls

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
    standardButtons: Dialog.Cancel
    title: qsTr("请确认")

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

    footer: DialogButtonBox {
        SoftButton {
            text: qsTr("取消")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }

        PrimaryButton {
            text: root.confirmText
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }

        onAccepted: {
            root.close();
            root.acceptedAction();
        }
        onRejected: {
            root.close();
            root.rejectedAction();
        }
    }
}
