import QtQuick
import QtQuick.Controls

Dialog {
    id: root

    property string message
    property string confirmText: qsTr("确认")
    signal acceptedAction
    signal rejectedAction

    anchors.centerIn: parent
    modal: true
    standardButtons: Dialog.Cancel
    title: qsTr("请确认")

    contentItem: Label {
        width: 280
        text: root.message
        wrapMode: Text.WordWrap
    }

    footer: DialogButtonBox {
        Button {
            text: qsTr("取消")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }

        Button {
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
