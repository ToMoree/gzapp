import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root

    width: 420
    height: 760
    minimumWidth: 320
    minimumHeight: 520
    visible: true
    title: qsTr("钩织进度")

    AppController {
        id: appController
        objectName: "appController"
    }

    header: ToolBar {
        Label {
            anchors.centerIn: parent
            text: qsTr("钩织进度")
            font.pixelSize: 20
            font.bold: true
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            width: parent.width
            spacing: 20

            Item {
                Layout.preferredHeight: 12
            }

            Label {
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                Layout.fillWidth: true
                text: qsTr("正式应用入口已经可以在桌面和 Android 上运行。")
                wrapMode: Text.WordWrap
                font.pixelSize: 22
                font.bold: true
            }

            Frame {
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                Layout.fillWidth: true

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 12

                    Label {
                        Layout.fillWidth: true
                        text: appController.statusText
                        wrapMode: Text.WordWrap
                        font.pixelSize: 18
                        font.bold: true
                        color: appController.ready ? "#287d3c" : "#a23b32"
                    }

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Schema 版本：%1").arg(appController.schemaVersion)
                        visible: appController.ready
                    }

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("数据库位置\n%1").arg(appController.databasePath)
                        wrapMode: Text.WrapAnywhere
                    }

                    Button {
                        text: qsTr("重试初始化")
                        visible: appController.initializationComplete && !appController.ready
                        onClicked: appController.initialize()
                    }
                }
            }

            Label {
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                Layout.fillWidth: true
                text: qsTr("下一阶段将在这个入口接入 Pattern 列表和制作流程。")
                wrapMode: Text.WordWrap
                opacity: 0.7
            }

            Item {
                Layout.fillHeight: true
            }
        }
    }
}
