import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    signal backRequested
    signal pasteTextRequested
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
            text: qsTr("图片识别（暂未开放）")
            enabled: false
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("图片识别入口已保留，后续版本再接入识别能力。")
            wrapMode: Text.WordWrap
            color: AppTheme.textSecondary
        }

        Item {
            Layout.fillHeight: true
        }
    }
}
