pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root
    property var viewModel
    signal backRequested
    signal projectCompleted
    signal projectAbandoned

    function formattedTime(milliseconds) {
        const total = Math.max(0, Math.floor(milliseconds / 1000))
        const minutes = Math.floor(total / 60)
        const seconds = total % 60
        return minutes.toString().padStart(2, "0") + ":" + seconds.toString().padStart(2, "0")
    }

    function positionCurrentStep() {
        if (!viewModel || !viewModel.hasProject || stepList.count === 0) return
        stepList.positionViewAtIndex(viewModel.currentStepIndex, ListView.Center)
    }

    background: Rectangle { color: AppTheme.canvas }
    header: ToolBar {
        implicitHeight: 58
        background: Rectangle { color: AppTheme.canvas; border.color: AppTheme.outline }
        RowLayout { anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 8
            Button { implicitWidth: 48; implicitHeight: 48; icon.source: "../assets/icons/back.svg"; Accessible.name: qsTr("返回主页并暂停计时"); flat: true; onClicked: root.backRequested() }
            Label { Layout.fillWidth: true; text: qsTr("制作中"); horizontalAlignment: Text.AlignHCenter; font.weight: Font.DemiBold; color: AppTheme.textPrimary }
            Button { implicitWidth: 48; implicitHeight: 48; text: "···"; Accessible.name: qsTr("更多操作"); flat: true; onClicked: menu.open() }
        }
        Menu { id: menu; MenuItem { text: qsTr("放弃本次制作"); onTriggered: abandonDialog.open() } }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Item {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 12
            Layout.bottomMargin: 8
            implicitWidth: modeRow.implicitWidth + 8
            implicitHeight: modeRow.implicitHeight + 8

            Rectangle { anchors.fill: parent; radius: 12; color: "#E7E9DF" }
            Row {
                id: modeRow
                anchors.centerIn: parent
                spacing: 2
                Button { width: 78; height: 36; text: qsTr("简约"); flat: true; onClicked: root.viewModel.setDetailedMode(false); background: Rectangle { radius: 9; color: !root.viewModel || !root.viewModel.detailedMode ? AppTheme.surface : "transparent" } }
                Button { width: 78; height: 36; text: qsTr("详细"); flat: true; onClicked: root.viewModel.setDetailedMode(true); background: Rectangle { radius: 9; color: root.viewModel && root.viewModel.detailedMode ? AppTheme.surface : "transparent" } }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 24; Layout.rightMargin: 24; Layout.bottomMargin: 10
            spacing: 3
            Label { Layout.fillWidth: true; text: root.viewModel ? root.viewModel.patternName + " · " + root.viewModel.currentRoundLabel : ""; horizontalAlignment: Text.AlignHCenter; color: AppTheme.primaryDark; font.pixelSize: 11 }
            Label { Layout.fillWidth: true; text: root.viewModel && root.viewModel.atLastPosition ? qsTr("最后一步") : qsTr("第 %1 步").arg(root.viewModel ? root.viewModel.currentStepIndex + 1 : 0); horizontalAlignment: Text.AlignHCenter; font.family: "STSong"; font.pixelSize: 29; font.weight: Font.DemiBold; color: AppTheme.textPrimary }
            Label { Layout.fillWidth: true; text: (root.viewModel && root.viewModel.timingRunning ? qsTr("计时中 · ") : qsTr("已暂停 · ")) + root.formattedTime(root.viewModel ? root.viewModel.currentElapsedMs : 0); horizontalAlignment: Text.AlignHCenter; color: AppTheme.textSecondary; font.pixelSize: 11 }
            Label { Layout.fillWidth: true; visible: root.viewModel && root.viewModel.detailedMode && (root.viewModel.yarnName.length > 0 || root.viewModel.hookSize.length > 0); text: [root.viewModel ? root.viewModel.yarnName : "", root.viewModel ? root.viewModel.hookSize : ""].filter(v => v.length > 0).join(" · "); horizontalAlignment: Text.AlignHCenter; color: AppTheme.primaryDark; font.pixelSize: 11 }
        }

        Item {
            Layout.fillWidth: true; Layout.fillHeight: true
            Rectangle { x: 18; y: 8; width: 2; height: parent.height - 16; color: "#D7DCCF"; radius: 1
                Rectangle { x: -4; width: 10; height: Math.max(36, parent.height * stepList.visibleArea.heightRatio); y: (parent.height - height) * stepList.visibleArea.yPosition / Math.max(0.001, 1 - stepList.visibleArea.heightRatio); radius: 5; color: AppTheme.surface; border.color: "#97A489" }
            }
            ListView {
                id: stepList
                anchors.fill: parent; anchors.leftMargin: 34; anchors.rightMargin: 18
                model: root.viewModel ? root.viewModel.steps : null
                spacing: 9; clip: true
                topMargin: 6; bottomMargin: 16
                delegate: Rectangle {
                    id: stepCard
                    required property int index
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
                    implicitHeight: content.implicitHeight + 28
                    radius: 14
                    color: stepCard.isCurrent ? AppTheme.surfaceAccent : AppTheme.surface
                    border.width: stepCard.isCurrent ? 2 : 1
                    border.color: stepCard.isCurrent ? AppTheme.primary : AppTheme.outline
                    opacity: stepCard.executionStatus === 2 ? 0.7 : 1
                    RowLayout {
                        id: content
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 14
                        spacing: 10
                        Rectangle { Layout.preferredWidth: 30; Layout.preferredHeight: 30; radius: 9; color: stepCard.isCurrent ? AppTheme.primaryDark : "#EEF0E9"; Label { anchors.centerIn: parent; text: stepCard.index + 1; color: stepCard.isCurrent ? "white" : AppTheme.textSecondary; font.weight: Font.DemiBold } }
                        ColumnLayout { Layout.fillWidth: true; spacing: 4
                            Label { text: stepCard.isCurrent ? (root.viewModel && root.viewModel.timingRunning ? qsTr("正在制作") : qsTr("已暂停")) : stepCard.executionStatus === 1 ? qsTr("已完成 · %1").arg(root.formattedTime(stepCard.elapsedMs)) : qsTr("未开始"); color: stepCard.isCurrent ? AppTheme.primaryDark : AppTheme.textSecondary; font.pixelSize: 10; font.weight: stepCard.isCurrent ? Font.DemiBold : Font.Normal }
                            Label { Layout.fillWidth: true; text: stepCard.instruction; wrapMode: Text.WordWrap; color: AppTheme.textPrimary; font.pixelSize: stepCard.isCurrent ? 14 : 13; lineHeight: 1.35 }
                            Label { Layout.fillWidth: true; visible: root.viewModel && root.viewModel.detailedMode && root.viewModel.notes.length > 0 && stepCard.isCurrent; text: root.viewModel ? root.viewModel.notes : ""; wrapMode: Text.WordWrap; color: AppTheme.textSecondary; font.pixelSize: 10 }
                        }
                        Button { visible: stepCard.canStart || stepCard.canRestart; implicitWidth: 76; implicitHeight: 48; flat: true; text: stepCard.canRestart ? qsTr("重新开始") : qsTr("开始"); onClicked: stepCard.canRestart ? root.viewModel.restartFrom(stepCard.roundIndex, stepCard.stepIndex) : root.viewModel.jumpTo(stepCard.roundIndex, stepCard.stepIndex) }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 78; color: Qt.rgba(1, 0.996, 0.98, 0.98); border.color: AppTheme.outline
            RowLayout { anchors.fill: parent; anchors.margins: 12; spacing: 10
                SoftButton { Layout.fillWidth: true; visible: !root.viewModel || !root.viewModel.atLastPosition; text: root.viewModel && root.viewModel.timingRunning ? qsTr("暂停计时") : qsTr("继续计时"); icon.source: root.viewModel && root.viewModel.timingRunning ? "../assets/icons/pause.svg" : "../assets/icons/play.svg"; onClicked: root.viewModel.timingRunning ? root.viewModel.pauseTiming() : root.viewModel.resumeTiming() }
                PrimaryButton { Layout.fillWidth: true; text: root.viewModel && root.viewModel.atLastPosition ? qsTr("完成") : qsTr("下一步"); onClicked: { if (root.viewModel.atLastPosition) { if (root.viewModel.finish()) root.projectCompleted() } else root.viewModel.moveNext() } }
                SoftButton { Layout.fillWidth: true; visible: root.viewModel && root.viewModel.atLastPosition; text: qsTr("再做一个"); onClicked: root.viewModel.finishAndRestart() }
            }
        }
    }

    Connections { target: root.viewModel; function onPositionChanged() { root.positionCurrentStep() } }
    Component.onCompleted: positionCurrentStep()
    ConfirmActionDialog { id: abandonDialog; message: qsTr("放弃后会删除这次制作进度，原图解仍会保留。"); confirmText: qsTr("确认放弃"); onAcceptedAction: if (root.viewModel.abandon()) root.projectAbandoned() }
}
