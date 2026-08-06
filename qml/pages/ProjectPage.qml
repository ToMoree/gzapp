pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    property var viewModel
    signal backRequested
    signal projectEnded

    function formattedTime(milliseconds) {
        const totalSeconds = Math.floor(milliseconds / 1000);
        const hours = Math.floor(totalSeconds / 3600);
        const minutes = Math.floor((totalSeconds % 3600) / 60);
        const seconds = totalSeconds % 60;
        if (hours > 0)
            return hours + ":" + String(minutes).padStart(2, "0") + ":" + String(seconds).padStart(2, "0");
        return String(minutes).padStart(2, "0") + ":" + String(seconds).padStart(2, "0");
    }

    padding: 16

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        PageTitle {
            Layout.fillWidth: true
            title: root.viewModel ? root.viewModel.patternName : qsTr("制作")
            subtitle: root.viewModel && root.viewModel.timingRunning ? qsTr("正在计时") : qsTr("计时已暂停")
            onBackRequested: root.backRequested()
        }

        ErrorBanner {
            Layout.fillWidth: true
            message: root.viewModel ? root.viewModel.errorMessage : ""
            onDismissed: root.viewModel.clearError()
        }

        Frame {
            Layout.fillWidth: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 8

                Label {
                    Layout.fillWidth: true
                    text: root.viewModel ? root.viewModel.currentRoundLabel : ""
                    font.pixelSize: 20
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                }

                Label {
                    Layout.fillWidth: true
                    text: root.viewModel ? root.viewModel.currentInstruction : ""
                    font.pixelSize: 26
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }

                Label {
                    Layout.fillWidth: true
                    visible: root.viewModel && root.viewModel.repeatTotal > 1
                    text: root.viewModel ? qsTr("%1 / %2").arg(root.viewModel.currentRepeat).arg(root.viewModel.repeatTotal) : ""
                    font.pixelSize: 20
                    horizontalAlignment: Text.AlignHCenter
                }

                Label {
                    Layout.fillWidth: true
                    text: root.viewModel ? root.formattedTime(root.viewModel.currentElapsedMs) : "00:00"
                    horizontalAlignment: Text.AlignHCenter
                    opacity: 0.7
                }
            }
        }

        ListView {
            id: stepList

            Layout.fillWidth: true
            Layout.fillHeight: true
            model: root.viewModel ? root.viewModel.steps : null
            spacing: 6
            clip: true

            delegate: Frame {
                id: stepCard

                required property string roundLabel
                required property string instruction
                required property int roundIndex
                required property int stepIndex
                required property bool isCurrent
                required property int executionStatus
                required property bool hasElapsedTime
                required property double elapsedMs

                width: stepList.width
                opacity: stepCard.isCurrent ? 1 : 0.58
                background: Rectangle {
                    color: stepCard.isCurrent ? "#e9f3ff" : "#f4f4f4"
                    radius: 8
                    border.color: stepCard.isCurrent ? "#3d7dbd" : "#d0d0d0"
                }

                RowLayout {
                    anchors.fill: parent
                    spacing: 10

                    Label {
                        text: stepCard.roundLabel
                        font.bold: true
                    }

                    Label {
                        Layout.fillWidth: true
                        text: stepCard.instruction
                        wrapMode: Text.WordWrap
                    }

                    Label {
                        visible: stepCard.hasElapsedTime
                        text: root.formattedTime(stepCard.elapsedMs)
                    }

                    Button {
                        visible: root.viewModel && root.viewModel.canMovePrevious === false && !stepCard.isCurrent
                        text: qsTr("开始")
                        onClicked: root.viewModel.jumpTo(stepCard.roundIndex, stepCard.stepIndex)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Button {
                Layout.preferredWidth: 110
                text: qsTr("上一步")
                enabled: root.viewModel && root.viewModel.canMovePrevious && !root.viewModel.busy
                onClicked: root.viewModel.movePrevious()
            }

            Button {
                Layout.fillWidth: true
                text: qsTr("下一步")
                enabled: root.viewModel && !root.viewModel.busy
                highlighted: true
                onClicked: root.viewModel.moveNext()
            }

            ToolButton {
                text: qsTr("放弃")
                onClicked: abandonDialog.open()
            }
        }
    }

    ConfirmActionDialog {
        id: completionDialog

        message: qsTr("完成后将删除本次制作进度，原图解会保留。此操作无法恢复。")
        confirmText: qsTr("完成制作")
        onAcceptedAction: {
            if (root.viewModel.finish())
                root.projectEnded();
        }
        onRejectedAction: root.viewModel.cancelCompletion()
    }

    ConfirmActionDialog {
        id: abandonDialog

        message: qsTr("放弃后将删除当前制作进度，原图解会保留。此操作无法恢复。")
        confirmText: qsTr("确认放弃")
        onAcceptedAction: {
            if (root.viewModel.abandon())
                root.projectEnded();
        }
    }

    Connections {
        target: root.viewModel

        function onCompletionRequiredChanged() {
            if (root.viewModel.completionRequired)
                completionDialog.open();
        }
    }
}
