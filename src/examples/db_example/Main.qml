pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import GzApp.DbExample

ApplicationWindow {
    width: 1120
    height: 720
    minimumWidth: 820
    minimumHeight: 560
    visible: true
    title: qsTr("database/base 分步演示")
    color: "#f4f5f7"

    DemoRunner {
        id: runner
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        RowLayout {
            Layout.fillWidth: true

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Label {
                    text: qsTr("SQLite 基础封装分步验证")
                    font.pixelSize: 24
                    font.bold: true
                    color: "#202124"
                }

                Label {
                    text: qsTr("每执行一步，可以先用 SQLite 工具核对数据，再继续下一步。")
                    color: "#5f6368"
                }
            }

            Button {
                text: qsTr("全部测试")
                enabled: !runner.running
                highlighted: true
                onClicked: runner.runAllTests()
            }

            Button {
                text: qsTr("重新开始")
                enabled: !runner.running
                onClicked: runner.resetDemo()
            }
        }

        TextArea {
            Layout.fillWidth: true
            Layout.preferredHeight: 42
            text: qsTr("数据库：%1").arg(runner.databasePath)
            readOnly: true
            selectByMouse: true
            wrapMode: Text.WrapAnywhere
            color: "#3c4043"
            font.family: "Consolas"
            background: Rectangle {
                color: "#ffffff"
                border.color: "#dadce0"
                radius: 6
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 44
            radius: 8
            color: runner.running ? "#e8f0fe"
                                  : (runner.lastStepPassed ? "#e6f4ea" : "#f1f3f4")

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14

                BusyIndicator {
                    running: runner.running
                    visible: runner.running
                    implicitWidth: 26
                    implicitHeight: 26
                }

                Label {
                    Layout.fillWidth: true
                    text: runner.status
                    color: runner.running ? "#174ea6"
                                          : (runner.lastStepPassed ? "#137333" : "#5f6368")
                    font.bold: true
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            Frame {
                Layout.preferredWidth: 430
                Layout.fillHeight: true
                padding: 8

                ListView {
                    id: stepList
                    anchors.fill: parent
                    clip: true
                    spacing: 8
                    model: runner.stepNames

                    delegate: Rectangle {
                        id: stepDelegate

                        required property int index
                        required property string modelData

                        width: stepList.width
                        height: 92
                        radius: 8
                        color: stepDelegate.index === runner.nextStepIndex ? "#eef3fd" : "#ffffff"
                        border.color: runner.stepStatuses[stepDelegate.index] === qsTr("通过") ? "#81c995"
                                      : (runner.stepStatuses[stepDelegate.index] === qsTr("失败") ? "#f28b82" : "#dadce0")

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 10

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 3

                                Label {
                                    Layout.fillWidth: true
                                    text: qsTr("%1. %2").arg(stepDelegate.index + 1).arg(stepDelegate.modelData)
                                    font.bold: true
                                    color: "#202124"
                                }

                                Label {
                                    Layout.fillWidth: true
                                    text: runner.stepDescriptions[stepDelegate.index]
                                    wrapMode: Text.WordWrap
                                    font.pixelSize: 12
                                    color: "#5f6368"
                                }
                            }

                            ColumnLayout {
                                Layout.alignment: Qt.AlignVCenter

                                Label {
                                    Layout.alignment: Qt.AlignHCenter
                                    text: runner.stepStatuses[stepDelegate.index]
                                    color: runner.stepStatuses[stepDelegate.index] === qsTr("通过") ? "#137333"
                                           : (runner.stepStatuses[stepDelegate.index] === qsTr("失败") ? "#c5221f" : "#5f6368")
                                    font.bold: true
                                }

                                Button {
                                    text: qsTr("执行")
                                    enabled: !runner.running && stepDelegate.index === runner.nextStepIndex
                                    onClicked: runner.runStep(stepDelegate.index)
                                }
                            }
                        }
                    }
                }
            }

            ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true

                TextArea {
                    text: runner.logLines.join("\n")
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.Wrap
                    font.family: "Consolas"
                    font.pixelSize: 13
                    color: "#202124"
                    background: Rectangle {
                        color: "white"
                        border.color: "#dadce0"
                        radius: 8
                    }
                }
            }
        }
    }
}
