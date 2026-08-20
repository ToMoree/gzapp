import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root
    property var viewModel
    background: Rectangle {
        color: AppTheme.canvas
    }
    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: column.implicitHeight + 40
        ColumnLayout {
            id: column
            x: Math.max(20, (parent.width - Math.min(parent.width - 40, 620)) / 2)
            width: Math.min(parent.width - 40, 620)
            spacing: 18
            Item {
                Layout.preferredHeight: 12
            }
            Label {
                text: qsTr("LOCAL PROFILE")
                color: AppTheme.primaryDark
                font.pixelSize: 10
                font.letterSpacing: 1.5
            }
            Label {
                text: qsTr("我的")
                font.family: "STSong"
                font.pixelSize: 29
                font.weight: Font.DemiBold
                color: AppTheme.textPrimary
            }
            SoftCard {
                Layout.fillWidth: true
                Layout.preferredHeight: 96
                elevated: true
                RowLayout {
                    anchors.fill: parent
                    spacing: 14
                    Rectangle {
                        Layout.preferredWidth: 58
                        Layout.preferredHeight: 58
                        radius: 29
                        color: "#81986B"
                        Label {
                            anchors.centerIn: parent
                            text: qsTr("青")
                            color: "white"
                            font.pixelSize: 22
                            font.weight: Font.DemiBold
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("青苔团子")
                            font.pixelSize: 19
                            font.weight: Font.DemiBold
                            color: AppTheme.textPrimary
                        }
                        Label {
                            text: qsTr("本地体验账号 · 数据仅保存在设备")
                            color: AppTheme.textSecondary
                            font.pixelSize: 11
                        }
                    }
                }
            }
            Label {
                text: qsTr("制作偏好")
                font.pixelSize: 17
                font.weight: Font.DemiBold
                color: AppTheme.textPrimary
            }
            SoftCard {
                Layout.fillWidth: true
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 58
                        ColumnLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("默认详细模式")
                                color: AppTheme.textPrimary
                                font.weight: Font.DemiBold
                            }
                            Label {
                                text: qsTr("显示线材、钩针与针法")
                                color: AppTheme.textSecondary
                                font.pixelSize: 10
                            }
                        }
                        Switch {
                            checked: root.viewModel ? root.viewModel.detailedMode : false
                            onToggled: if (root.viewModel)
                                root.viewModel.setDetailedMode(checked)
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: AppTheme.outline
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 58
                        ColumnLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("计时显示")
                                color: AppTheme.textPrimary
                                font.weight: Font.DemiBold
                            }
                            Label {
                                text: qsTr("制作页显示当前步骤与累计时间")
                                color: AppTheme.textSecondary
                                font.pixelSize: 10
                            }
                        }
                        Label {
                            text: qsTr("已启用")
                            color: AppTheme.primaryDark
                            font.pixelSize: 11
                        }
                    }
                }
            }
            Label {
                text: qsTr("数据")
                font.pixelSize: 17
                font.weight: Font.DemiBold
                color: AppTheme.textPrimary
            }
            SoftCard {
                Layout.fillWidth: true
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0
                    Repeater {
                        model: [
                            {
                                title: qsTr("备份与恢复"),
                                sub: qsTr("暂未连接云端")
                            },
                            {
                                title: qsTr("导出全部数据"),
                                sub: qsTr("本地导出能力尚未开放")
                            }
                        ]
                        delegate: RowLayout {
                            id: candidateRow
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredHeight: 62
                            opacity: 0.66
                            ColumnLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: candidateRow.modelData.title
                                    color: AppTheme.textPrimary
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: candidateRow.modelData.sub
                                    color: AppTheme.textSecondary
                                    font.pixelSize: 10
                                }
                            }
                            Label {
                                text: qsTr("计划中")
                                color: AppTheme.textSecondary
                                font.pixelSize: 10
                            }
                        }
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("gzapp · 本地优先版本")
                horizontalAlignment: Text.AlignHCenter
                color: AppTheme.textSecondary
                font.pixelSize: 10
            }
        }
    }
}
