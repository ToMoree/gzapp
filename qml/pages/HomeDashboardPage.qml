pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    property var viewModel
    signal createRequested
    signal continueActiveRequested
    signal continueProjectRequested(string projectId)

    background: Rectangle {
        color: AppTheme.canvas
    }

    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: contentColumn.implicitHeight + 40
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: contentColumn
            x: Math.max(20, (parent.width - Math.min(parent.width - 40, 680)) / 2)
            width: Math.min(parent.width - 40, 680)
            spacing: 20

            Item {
                Layout.preferredHeight: 8
            }

            Label {
                text: "gzapp"
                color: AppTheme.primaryDark
                font.family: "Georgia"
                font.pixelSize: 43
            }

            Label {
                text: qsTr("下午好，钩织愉快")
                color: AppTheme.textPrimary
                font.family: "STSong"
                font.pixelSize: 27
                font.weight: Font.DemiBold
            }

            Label {
                text: Qt.formatDate(new Date(), "yyyy-MM-dd") + qsTr(" · 继续享受一针一线的时光吧。")
                color: AppTheme.textSecondary
                font.pixelSize: 13
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: AppTheme.outline
            }

            Label {
                text: qsTr("上次制作")
                font.family: "STSong"
                font.pixelSize: 21
                font.weight: Font.DemiBold
                color: AppTheme.textPrimary
            }

            SoftCard {
                Layout.fillWidth: true
                Layout.preferredHeight: root.viewModel && root.viewModel.hasActiveProject ? 164 : 220
                fillColor: AppTheme.surface
                elevated: true
                padding: 14

                RowLayout {
                    anchors.fill: parent
                    spacing: 14
                    visible: root.viewModel && root.viewModel.hasActiveProject

                    TextureCover {
                        Layout.preferredWidth: 104
                        Layout.fillHeight: true
                        tint: "#A88768"
                        imageSource: root.viewModel ? root.viewModel.activeCoverUrl : ""
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 7

                        Label {
                            Layout.fillWidth: true
                            text: root.viewModel ? root.viewModel.activeProjectName : ""
                            elide: Text.ElideRight
                            font.pixelSize: 19
                            font.weight: Font.DemiBold
                            color: AppTheme.textPrimary
                        }
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("当前步骤：%1").arg(root.viewModel ? root.viewModel.activeInstruction : "")
                            elide: Text.ElideRight
                            color: AppTheme.textSecondary
                            font.pixelSize: 12
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 7
                                radius: 4
                                color: "#ECEAE1"
                                Rectangle {
                                    width: parent.width * (root.viewModel ? root.viewModel.activeProgressPercent / 100 : 0)
                                    height: parent.height
                                    radius: parent.radius
                                    color: AppTheme.primary
                                    Behavior on width {
                                        NumberAnimation {
                                            duration: 220
                                        }
                                    }
                                }
                            }
                            Label {
                                text: (root.viewModel ? root.viewModel.activeProgressPercent : 0) + "%"
                                color: AppTheme.primaryDark
                                font.weight: Font.DemiBold
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("已自动保存")
                                color: AppTheme.textSecondary
                                font.pixelSize: 11
                            }
                            PrimaryButton {
                                text: qsTr("继续")
                                implicitWidth: 82
                                onClicked: root.continueActiveRequested()
                            }
                        }
                    }
                }

                ColumnLayout {
                    anchors.centerIn: parent
                    width: Math.min(parent.width - 32, 300)
                    spacing: 8
                    visible: !root.viewModel || !root.viewModel.hasActiveProject
                    Image {
                        Layout.alignment: Qt.AlignHCenter
                        source: "../assets/gzapp/empty-crochet.svg"
                        sourceSize.width: 88
                        sourceSize.height: 62
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: qsTr("还没有进行中的制作")
                        color: AppTheme.textPrimary
                        font.pixelSize: 17
                        font.weight: Font.DemiBold
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("新建或从图解库选一份图解开始。")
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        color: AppTheme.textSecondary
                    }
                    SoftButton {
                        Layout.alignment: Qt.AlignHCenter
                        text: qsTr("新建图解")
                        onClicked: root.createRequested()
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: root.viewModel && root.viewModel.projectCount === 0 ? qsTr("新建图解") : qsTr("进行中的图解")
                    font.family: "STSong"
                    font.pixelSize: 21
                    font.weight: Font.DemiBold
                    color: AppTheme.textPrimary
                }
                Button {
                    visible: root.viewModel && root.viewModel.projectCount > 0
                    implicitWidth: 88
                    implicitHeight: 68
                    text: qsTr("新建图解")
                    onClicked: root.createRequested()
                    icon.source: "../assets/icons/plus.svg"
                    display: AbstractButton.TextUnderIcon
                    background: Rectangle {
                        color: AppTheme.surfaceAccent
                        border.color: "#D8DFCD"
                        radius: 14
                    }
                }
            }

            Button {
                Layout.fillWidth: true
                Layout.preferredHeight: 72
                visible: root.viewModel && root.viewModel.projectCount === 0
                onClicked: root.createRequested()
                contentItem: RowLayout {
                    Image {
                        source: "../assets/icons/plus.svg"
                        sourceSize.width: 26
                        sourceSize.height: 26
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label {
                            text: qsTr("创建你的图解")
                            color: AppTheme.textPrimary
                            font.pixelSize: 16
                            font.weight: Font.DemiBold
                        }
                        Label {
                            text: qsTr("粘贴文本、逐步录入或图片识别")
                            color: AppTheme.textSecondary
                            font.pixelSize: 11
                        }
                    }
                    Image {
                        source: "../assets/icons/chevron.svg"
                        sourceSize.width: 20
                        sourceSize.height: 20
                    }
                }
                background: Rectangle {
                    color: AppTheme.surface
                    border.color: "#D8DFCD"
                    radius: 16
                }
            }

            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: contentHeight
                interactive: false
                spacing: 0
                model: root.viewModel ? root.viewModel.projects : null

                delegate: Item {
                    id: pausedItem
                    required property int index
                    required property string projectId
                    required property string patternName
                    required property string currentInstruction
                    required property int progressPercent
                    required property int projectStatus
                    required property url coverUrl
                    width: ListView.view.width
                    height: projectStatus === 1 ? 102 : 0
                    visible: projectStatus === 1

                    RowLayout {
                        anchors.fill: parent
                        spacing: 12
                        TextureCover {
                            Layout.preferredWidth: 78
                            Layout.preferredHeight: 80
                            imageSource: pausedItem.coverUrl
                            tint: pausedItem.index % 2 ? "#C5A474" : "#81986B"
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 5
                            Label {
                                Layout.fillWidth: true
                                text: pausedItem.patternName
                                elide: Text.ElideRight
                                font.pixelSize: 17
                                font.weight: Font.DemiBold
                                color: AppTheme.textPrimary
                            }
                            Label {
                                Layout.fillWidth: true
                                text: pausedItem.currentInstruction
                                elide: Text.ElideRight
                                color: AppTheme.textSecondary
                                font.pixelSize: 11
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 6
                                    radius: 3
                                    color: "#ECEAE1"
                                    Rectangle {
                                        width: parent.width * pausedItem.progressPercent / 100
                                        height: parent.height
                                        radius: 3
                                        color: AppTheme.primary
                                    }
                                }
                                Label {
                                    text: pausedItem.progressPercent + "%"
                                    color: AppTheme.primaryDark
                                    font.pixelSize: 11
                                }
                            }
                        }
                        Button {
                            implicitWidth: 48
                            implicitHeight: 48
                            icon.source: "../assets/icons/chevron.svg"
                            Accessible.name: qsTr("继续制作 %1").arg(pausedItem.patternName)
                            flat: true
                            onClicked: root.continueProjectRequested(pausedItem.projectId)
                        }
                    }
                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        height: 1
                        color: AppTheme.outline
                    }
                }
            }
        }
    }
}
