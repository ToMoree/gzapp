import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    signal backRequested
    signal pasteTextRequested
    signal imageRecognitionRequested
    signal stepByStepRequested

    padding: 20
    background: Rectangle {
        color: AppTheme.canvas
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: AppTheme.spaceMedium

        PageTitle {
            Layout.fillWidth: true
            title: qsTr("新建图解")
            subtitle: qsTr("选择一种创建方式")
            onBackRequested: root.backRequested()
        }

        SoftCard {
            Layout.fillWidth: true
            fillColor: AppTheme.surfaceAccent
            outlineColor: "#DDE8CF"

            ColumnLayout {
                anchors.fill: parent
                spacing: 6

                Label {
                    text: qsTr("把现有图解轻松整理成步骤")
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                    color: AppTheme.primaryDark
                }

                Label {
                    Layout.fillWidth: true
                    text: qsTr("支持常见的 R、Rnd 和纯数字圈号写法")
                    wrapMode: Text.WordWrap
                    color: AppTheme.textSecondary
                }
            }
        }

        PrimaryButton {
            Layout.fillWidth: true
            Layout.preferredHeight: 64
            text: qsTr("从粘贴文本创建")
            onClicked: root.pasteTextRequested()
        }

        SoftButton {
            Layout.fillWidth: true
            Layout.preferredHeight: 64
            text: qsTr("按步骤新建")
            onClicked: root.stepByStepRequested()
        }

        SoftButton {
            Layout.fillWidth: true
            Layout.preferredHeight: 64
            text: qsTr("从图片识别文字")
            onClicked: root.imageRecognitionRequested()
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("首版使用本地 OCR，识别结果可修改后再检查格式。")
            wrapMode: Text.WordWrap
            color: AppTheme.textSecondary
        }

        Item {
            Layout.fillHeight: true
        }
    }
}
