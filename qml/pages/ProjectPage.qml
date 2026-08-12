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

    function positionCurrentStep() {
        if (!root.viewModel || root.viewModel.stepCount <= 0)
            return;

        const currentIndex = root.viewModel.currentStepIndex;
        Qt.callLater(function() {
            if (currentIndex === 0)
                stepList.positionViewAtBeginning();
            else
                stepList.positionViewAtIndex(currentIndex - 1, ListView.Beginning);
        });
    }

    padding: 16
    background: Rectangle {
        color: AppTheme.canvas
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: AppTheme.spaceMedium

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

        SoftCard {
            Layout.fillWidth: true
            Layout.preferredHeight: 178
            fillColor: AppTheme.surfaceAccent
            outlineColor: "#DDE8CF"
            cornerRadius: AppTheme.radiusLarge

            ColumnLayout {
                anchors.fill: parent
                spacing: AppTheme.spaceSmall

                Label {
                    Layout.fillWidth: true
                    text: root.viewModel ? root.viewModel.currentRoundLabel : ""
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                    color: AppTheme.primaryDark
                    horizontalAlignment: Text.AlignLeft
                }

                Label {
                    Layout.fillWidth: true
                    text: root.viewModel ? root.viewModel.currentInstruction : ""
                    font.pixelSize: 28
                    font.weight: Font.DemiBold
                    color: AppTheme.textPrimary
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap
                }

                Label {
                    Layout.fillWidth: true
                    visible: root.viewModel && root.viewModel.repeatTotal > 1
                    text: root.viewModel ? qsTr("%1 / %2").arg(root.viewModel.currentRepeat).arg(root.viewModel.repeatTotal) : ""
                    font.pixelSize: 18
                    color: AppTheme.primaryDark
                    horizontalAlignment: Text.AlignLeft
                }

                Label {
                    Layout.fillWidth: true
                    text: root.viewModel ? root.formattedTime(root.viewModel.currentElapsedMs) : "00:00"
                    horizontalAlignment: Text.AlignLeft
                    color: AppTheme.textSecondary
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: AppTheme.spaceSmall

            Item {
                Layout.preferredWidth: 14
                Layout.fillHeight: true

                readonly property real scrollableRatio: Math.max(0, 1 - stepList.visibleArea.heightRatio)
                readonly property real scrollProgress: scrollableRatio > 0
                    ? Math.max(0, Math.min(1, stepList.visibleArea.yPosition / scrollableRatio))
                    : 0

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 4
                    height: parent.height
                    radius: 2
                    color: AppTheme.outline
                }

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: (parent.height - height) * parent.scrollProgress
                    width: 8
                    height: Math.max(28, parent.height * Math.min(1, stepList.visibleArea.heightRatio))
                    radius: 4
                    color: AppTheme.primary

                    Behavior on y {
                        NumberAnimation {
                            duration: 180
                        }
                    }
                }

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: root.viewModel && root.viewModel.stepCount > 1
                        ? (parent.height - height) * root.viewModel.currentStepIndex
                          / (root.viewModel.stepCount - 1)
                        : (parent.height - height) / 2
                    width: 12
                    height: 12
                    radius: 6
                    color: AppTheme.primaryDark
                    border.width: 2
                    border.color: AppTheme.canvas

                    Behavior on y {
                        NumberAnimation {
                            duration: 180
                        }
                    }
                }
            }

            ListView {
                id: stepList

                Layout.fillWidth: true
                Layout.fillHeight: true
                model: root.viewModel ? root.viewModel.steps : null
                spacing: AppTheme.spaceSmall
                clip: true

                header: Item {
                    width: stepList.width
                    height: 76 + stepList.spacing
                }

                footer: Item {
                    width: stepList.width
                    height: Math.max(0, stepList.height - 94 - 76 - stepList.spacing)
                }

                delegate: SoftCard {
                    id: stepCard

                    required property string roundLabel
                    required property string instruction
                    required property int roundIndex
                    required property int stepIndex
                    required property bool isCurrent
                    required property bool canStart
                    required property bool canRestart
                    required property int executionStatus
                    required property bool hasElapsedTime
                    required property double elapsedMs

                    width: stepList.width
                    height: stepCard.isCurrent ? 94 : 76
                    padding: AppTheme.spaceMedium
                    fillColor: stepCard.isCurrent ? AppTheme.surfaceAccent : AppTheme.surface
                    outlineColor: stepCard.isCurrent ? "#CBDDB6" : AppTheme.outline
                    cornerRadius: AppTheme.radiusMedium
                    opacity: stepCard.executionStatus === 2 ? 0.68 : 1

                    RowLayout {
                        anchors.fill: parent
                        spacing: 10

                        Rectangle {
                            Layout.preferredWidth: 10
                            Layout.preferredHeight: 10
                            radius: 5
                            color: stepCard.isCurrent ? AppTheme.primary : stepCard.executionStatus === 2 ? AppTheme.outline : AppTheme.warmAccent
                        }

                        Label {
                            text: stepCard.roundLabel
                            font.weight: Font.DemiBold
                            color: stepCard.isCurrent ? AppTheme.primaryDark : AppTheme.textSecondary
                        }

                        Label {
                            Layout.fillWidth: true
                            text: stepCard.instruction
                            wrapMode: Text.WordWrap
                            color: AppTheme.textPrimary
                            font.pixelSize: stepCard.isCurrent ? 17 : 15
                        }

                        Label {
                            visible: stepCard.hasElapsedTime
                            text: root.formattedTime(stepCard.elapsedMs)
                            color: AppTheme.primaryDark
                            font.weight: Font.DemiBold
                        }

                        PrimaryButton {
                            visible: stepCard.canStart
                            enabled: root.viewModel && !root.viewModel.busy
                            text: qsTr("开始")
                            implicitWidth: 88
                            implicitHeight: 42
                            onClicked: root.viewModel.jumpTo(stepCard.roundIndex, stepCard.stepIndex)
                        }

                        SoftButton {
                            visible: stepCard.canRestart
                            enabled: root.viewModel && !root.viewModel.busy
                            text: qsTr("重新开始")
                            implicitWidth: 96
                            implicitHeight: 42
                            onClicked: root.viewModel.restartFrom(stepCard.roundIndex, stepCard.stepIndex)
                        }
                    }
                }
            }
        }

        SoftCard {
            Layout.fillWidth: true
            padding: AppTheme.spaceSmall
            cornerRadius: AppTheme.radiusLarge

            RowLayout {
                anchors.fill: parent
                spacing: AppTheme.spaceSmall

                SoftButton {
                    Layout.preferredWidth: 96
                    visible: !root.viewModel || !root.viewModel.atLastPosition
                    text: qsTr("放弃")
                    destructive: true
                    onClicked: abandonDialog.open()
                }

                PrimaryButton {
                    Layout.fillWidth: true
                    text: root.viewModel && root.viewModel.atLastPosition ? qsTr("完成") : qsTr("下一步")
                    enabled: root.viewModel && !root.viewModel.busy
                    onClicked: {
                        if (root.viewModel.atLastPosition) {
                            if (root.viewModel.finish())
                                root.projectEnded();
                        } else {
                            root.viewModel.moveNext();
                        }
                    }
                }

                SoftButton {
                    Layout.preferredWidth: 104
                    visible: root.viewModel && root.viewModel.atLastPosition
                    text: qsTr("再做一个")
                    enabled: root.viewModel && !root.viewModel.busy
                    onClicked: root.viewModel.finishAndRestart()
                }
            }
        }
    }

    Connections {
        target: root.viewModel

        function onPositionChanged() {
            root.positionCurrentStep();
        }
    }

    Component.onCompleted: positionCurrentStep()

    ConfirmActionDialog {
        id: abandonDialog

        message: qsTr("放弃后将删除当前制作进度，原图解会保留。此操作无法恢复。")
        confirmText: qsTr("确认放弃")
        onAcceptedAction: {
            if (root.viewModel.abandon())
                root.projectEnded();
        }
    }
}
