pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root
    property var viewModel
    property var historyViewModel
    property bool editBlocked: false
    signal backRequested
    signal editRequested
    signal startRequested(string patternId)
    signal shareRequested
    signal historyRequested
    signal deleteRequested(string patternId)

    background: Rectangle {
        color: AppTheme.canvas
    }

    header: ToolBar {
        implicitHeight: 58
        background: Rectangle {
            color: AppTheme.canvas
            border.color: AppTheme.outline
        }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            Button {
                implicitWidth: 48
                implicitHeight: 48
                icon.source: "../assets/icons/back.svg"
                Accessible.name: qsTr("返回图解库")
                flat: true
                onClicked: root.backRequested()
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("图解详情")
                horizontalAlignment: Text.AlignHCenter
                color: AppTheme.textPrimary
                font.weight: Font.DemiBold
            }
            Button {
                implicitWidth: 48
                implicitHeight: 48
                icon.source: "../assets/icons/share.svg"
                Accessible.name: qsTr("分享图解")
                flat: true
                onClicked: root.shareRequested()
            }
        }
    }

    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: detail.implicitHeight + 32
        clip: true
        ColumnLayout {
            id: detail
            x: Math.max(18, (parent.width - Math.min(parent.width - 36, 650)) / 2)
            width: Math.min(parent.width - 36, 650)
            spacing: 14
            Item {
                Layout.preferredHeight: 2
            }
            TextureCover {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(220, width * 0.52)
                tint: "#BD7D78"
                imageSource: root.viewModel ? root.viewModel.exampleImageUrl : ""
            }
            Label {
                text: qsTr("PATTERN")
                color: AppTheme.primaryDark
                font.pixelSize: 10
                font.letterSpacing: 1.5
            }
            Label {
                Layout.fillWidth: true
                text: root.viewModel ? root.viewModel.name : ""
                wrapMode: Text.WordWrap
                font.family: "STSong"
                font.pixelSize: 29
                font.weight: Font.DemiBold
                color: AppTheme.textPrimary
            }
            RowLayout {
                Layout.fillWidth: true
                Label {
                    visible: root.viewModel && root.viewModel.yarnName.length > 0
                    text: qsTr("线材 · %1").arg(root.viewModel ? root.viewModel.yarnName : "")
                    color: AppTheme.textSecondary
                    font.pixelSize: 11
                }
                Label {
                    visible: root.viewModel && root.viewModel.hookSize.length > 0
                    text: qsTr("钩针 · %1").arg(root.viewModel ? root.viewModel.hookSize : "")
                    color: AppTheme.textSecondary
                    font.pixelSize: 11
                }
                Item {
                    Layout.fillWidth: true
                }
                Button {
                    visible: root.historyViewModel && root.historyViewModel.count > 0
                    text: qsTr("制作历史")
                    flat: true
                    onClicked: root.historyRequested()
                }
            }
            SoftCard {
                Layout.fillWidth: true
                elevated: true
                visible: root.viewModel && (root.viewModel.yarnName.length > 0 || root.viewModel.hookSize.length > 0 || root.viewModel.yarnColors.length > 0 || root.viewModel.notes.length > 0)
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    Label {
                        text: qsTr("图解信息")
                        font.pixelSize: 17
                        font.weight: Font.DemiBold
                        color: AppTheme.textPrimary
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        visible: root.viewModel && root.viewModel.yarnColors.length > 0
                        Label {
                            text: qsTr("线色")
                            color: AppTheme.textSecondary
                        }
                        Repeater {
                            model: root.viewModel ? root.viewModel.yarnColors : []
                            delegate: Rectangle {
                                required property string modelData
                                width: 22
                                height: 22
                                radius: 11
                                color: modelData
                                border.color: Qt.darker(color, 1.15)
                            }
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: root.viewModel && root.viewModel.notes.length > 0
                        text: root.viewModel ? root.viewModel.notes : ""
                        wrapMode: Text.WordWrap
                        color: AppTheme.textSecondary
                    }
                }
            }
            Label {
                text: qsTr("详细步骤")
                font.family: "STSong"
                font.pixelSize: 20
                font.weight: Font.DemiBold
                color: AppTheme.textPrimary
            }
            Repeater {
                model: root.viewModel ? root.viewModel.rounds : null
                delegate: ColumnLayout {
                    id: roundBlock
                    required property string label
                    required property var steps
                    Layout.fillWidth: true
                    spacing: 0
                    Repeater {
                        model: roundBlock.steps
                        delegate: RowLayout {
                            id: detailStep
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.minimumHeight: 50
                            Label {
                                Layout.preferredWidth: 34
                                text: roundBlock.label
                                color: AppTheme.primaryDark
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                            }
                            Label {
                                Layout.fillWidth: true
                                text: detailStep.modelData.instruction
                                wrapMode: Text.WordWrap
                                color: AppTheme.textPrimary
                                font.pixelSize: 13
                            }
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: AppTheme.outline
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                SoftButton {
                    Layout.preferredWidth: 104
                    text: qsTr("修改步骤")
                    onClicked: root.editBlocked ? blockedDialog.open() : root.editRequested()
                }
                PrimaryButton {
                    Layout.fillWidth: true
                    text: root.editBlocked ? qsTr("继续制作") : qsTr("开始制作")
                    enabled: root.viewModel && root.viewModel.status === 1
                    onClicked: root.startRequested(root.viewModel.patternId)
                }
            }
            SoftButton {
                Layout.fillWidth: true
                Layout.bottomMargin: 18
                text: qsTr("删除图解")
                destructive: true
                onClicked: root.editBlocked ? blockedDialog.open() : deleteDialog.open()
            }
        }
    }

    Dialog {
        id: blockedDialog
        anchors.centerIn: parent
        modal: true
        title: qsTr("暂时不能修改")
        standardButtons: Dialog.Ok
        Label {
            width: 260
            text: qsTr("这个图解还有进行中的制作。请先完成或放弃，再回来修改。")
            wrapMode: Text.WordWrap
            color: AppTheme.textSecondary
        }
    }
    ConfirmActionDialog {
        id: deleteDialog
        message: qsTr("删除后无法恢复，确定删除这份图解吗？")
        confirmText: qsTr("删除")
        onAcceptedAction: if (root.viewModel)
            root.deleteRequested(root.viewModel.patternId)
    }
}
