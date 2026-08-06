pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    property var viewModel
    signal createRequested
    signal importRequested
    signal editRequested(string patternId)
    signal startRequested(string patternId)
    signal continueRequested

    property string pendingDeleteId

    padding: 20

    header: ToolBar {
        Label {
            anchors.centerIn: parent
            text: qsTr("钩织进度")
            font.pixelSize: 20
            font.bold: true
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 14

        ErrorBanner {
            Layout.fillWidth: true
            message: root.viewModel ? root.viewModel.errorMessage : ""
            onDismissed: root.viewModel.clearError()
        }

        Frame {
            Layout.fillWidth: true
            visible: root.viewModel && root.viewModel.hasActiveProject

            RowLayout {
                anchors.fill: parent

                ColumnLayout {
                    Layout.fillWidth: true

                    Label {
                        text: qsTr("正在制作")
                        font.bold: true
                        font.pixelSize: 18
                    }

                    Label {
                        text: qsTr("继续上次保存的位置")
                        opacity: 0.65
                    }
                }

                Button {
                    text: qsTr("继续")
                    onClicked: root.continueRequested()
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Label {
                Layout.fillWidth: true
                text: qsTr("我的图解")
                font.pixelSize: 20
                font.bold: true
            }

            Button {
                text: qsTr("粘贴文字")
                onClicked: root.importRequested()
            }

            Button {
                text: qsTr("新建")
                highlighted: true
                onClicked: root.createRequested()
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.viewModel && root.viewModel.patternCount === 0
            text: qsTr("还没有图解。\n可以手动新建，或粘贴带 R 圈号的文字图解。")
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            wrapMode: Text.WordWrap
            opacity: 0.65
        }

        ListView {
            id: patternList

            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.viewModel && root.viewModel.patternCount > 0
            spacing: 10
            clip: true
            model: root.viewModel ? root.viewModel.patterns : null

            delegate: Frame {
                id: patternCard

                required property string patternId
                required property string name
                required property int status
                required property bool canStart

                width: patternList.width

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true

                        Label {
                            Layout.fillWidth: true
                            text: patternCard.name
                            font.pixelSize: 18
                            font.bold: true
                            elide: Text.ElideRight
                        }

                        Label {
                            text: patternCard.canStart ? qsTr("可制作") : qsTr("草稿")
                            color: patternCard.canStart ? "#287d3c" : "#8a651b"
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true

                        Button {
                            text: qsTr("编辑")
                            onClicked: root.editRequested(patternCard.patternId)
                        }

                        Button {
                            text: qsTr("删除")
                            onClicked: {
                                root.pendingDeleteId = patternCard.patternId;
                                deleteDialog.open();
                            }
                        }

                        Item {
                            Layout.fillWidth: true
                        }

                        Button {
                            text: qsTr("开始制作")
                            enabled: patternCard.canStart && !root.viewModel.hasActiveProject
                            highlighted: true
                            onClicked: root.startRequested(patternCard.patternId)
                        }
                    }
                }
            }
        }
    }

    ConfirmActionDialog {
        id: deleteDialog

        message: qsTr("删除后无法恢复。确定删除这个图解吗？")
        confirmText: qsTr("删除")
        onAcceptedAction: root.viewModel.removePattern(root.pendingDeleteId)
    }
}
