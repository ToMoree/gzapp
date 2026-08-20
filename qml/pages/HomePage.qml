pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    property var viewModel
    signal createRequested
    signal editRequested(string patternId)
    signal startRequested(string patternId)
    signal continueRequested

    property string pendingDeleteId

    padding: 20
    background: Rectangle {
        color: AppTheme.canvas
    }

    header: ToolBar {
        implicitHeight: 76
        background: Rectangle {
            color: AppTheme.canvas
        }

        Label {
            anchors.left: parent.left
            anchors.leftMargin: 20
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("钩织进度")
            font.pixelSize: 27
            font.weight: Font.DemiBold
            color: AppTheme.textPrimary
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: AppTheme.spaceMedium

        ErrorBanner {
            Layout.fillWidth: true
            message: root.viewModel ? root.viewModel.errorMessage : ""
            onDismissed: root.viewModel.clearError()
        }

        SoftCard {
            Layout.fillWidth: true
            visible: root.viewModel && root.viewModel.hasActiveProject
            fillColor: AppTheme.surfaceAccent
            outlineColor: "#DDE8CF"
            elevated: true

            RowLayout {
                anchors.fill: parent

                ColumnLayout {
                    Layout.fillWidth: true

                    Label {
                        text: qsTr("正在制作")
                        font.weight: Font.DemiBold
                        font.pixelSize: 19
                        color: AppTheme.primaryDark
                    }

                    Label {
                        text: qsTr("继续上次保存的位置")
                        color: AppTheme.textSecondary
                    }
                }

                PrimaryButton {
                    text: qsTr("继续")
                    implicitWidth: 88
                    onClicked: root.continueRequested()
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Label {
                Layout.fillWidth: true
                text: qsTr("我的图解")
                font.pixelSize: 22
                font.weight: Font.DemiBold
                color: AppTheme.textPrimary
            }

            PrimaryButton {
                text: qsTr("新建")
                implicitWidth: 92
                onClicked: root.createRequested()
            }
        }

        SoftCard {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.viewModel && root.viewModel.patternCount === 0
            fillColor: AppTheme.surface

            Label {
                anchors.centerIn: parent
                width: Math.min(parent.width - 32, 280)
                text: qsTr("还没有图解\n从一份喜欢的钩织作品开始吧")
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                color: AppTheme.textSecondary
                font.pixelSize: 16
                lineHeight: 1.35
            }
        }

        ListView {
            id: patternList

            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.viewModel && root.viewModel.patternCount > 0
            spacing: AppTheme.spaceMedium
            clip: true
            model: root.viewModel ? root.viewModel.patterns : null

            delegate: SoftCard {
                id: patternCard
                elevated: true

                required property string patternId
                required property string name
                required property int status
                required property bool canStart

                width: patternList.width

                ColumnLayout {
                    anchors.fill: parent
                    spacing: AppTheme.spaceMedium

                    RowLayout {
                        Layout.fillWidth: true

                        Label {
                            Layout.fillWidth: true
                            text: patternCard.name
                            font.pixelSize: 19
                            font.weight: Font.DemiBold
                            color: AppTheme.textPrimary
                            elide: Text.ElideRight
                        }

                        Label {
                            text: patternCard.canStart ? qsTr("可制作") : qsTr("草稿")
                            color: patternCard.canStart ? AppTheme.primaryDark : AppTheme.warning
                            font.weight: Font.DemiBold
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true

                        SoftButton {
                            text: qsTr("编辑")
                            onClicked: root.editRequested(patternCard.patternId)
                        }

                        SoftButton {
                            text: qsTr("删除")
                            destructive: true
                            onClicked: {
                                root.pendingDeleteId = patternCard.patternId;
                                deleteDialog.open();
                            }
                        }

                        Item {
                            Layout.fillWidth: true
                        }

                        PrimaryButton {
                            text: qsTr("开始制作")
                            enabled: patternCard.canStart && !root.viewModel.hasActiveProject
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
