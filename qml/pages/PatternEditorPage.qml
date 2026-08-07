pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    property var viewModel
    property int pendingRoundIndex: -1
    property int pendingStepIndex: -1
    property bool deletingStep: false

    signal backRequested
    signal saved

    padding: 16
    background: Rectangle {
        color: AppTheme.canvas
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: AppTheme.spaceMedium

        PageTitle {
            Layout.fillWidth: true
            title: qsTr("编辑图解")
            subtitle: root.viewModel && root.viewModel.dirty ? qsTr("有未保存修改") : qsTr("修改已保存")
            onBackRequested: root.backRequested()
        }

        ErrorBanner {
            Layout.fillWidth: true
            message: root.viewModel ? root.viewModel.errorMessage : ""
            onDismissed: root.viewModel.clearError()
        }

        TextField {
            Layout.fillWidth: true
            implicitHeight: 56
            leftPadding: 16
            rightPadding: 16
            placeholderText: qsTr("图解名称")
            text: root.viewModel ? root.viewModel.name : ""
            onTextEdited: root.viewModel.changeName(text)

            background: Rectangle {
                color: AppTheme.surface
                radius: AppTheme.radiusMedium
                border.color: parent.activeFocus ? AppTheme.primary : AppTheme.outline
                border.width: parent.activeFocus ? 2 : 1
            }
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth

            ColumnLayout {
                width: parent.width
                spacing: AppTheme.spaceMedium

                Repeater {
                    model: root.viewModel ? root.viewModel.rounds : null

                    delegate: SoftCard {
                        id: roundCard

                        required property int index
                        required property string label
                        required property string sourceText
                        required property var steps

                        Layout.fillWidth: true

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: AppTheme.spaceMedium

                            RowLayout {
                                Layout.fillWidth: true

                                TextField {
                                    id: roundLabel

                                    Layout.fillWidth: true
                                    text: roundCard.label
                                    placeholderText: qsTr("圈标题，例如 R1")
                                    onEditingFinished: root.viewModel.updateRound(roundCard.index, text, roundSource.text)

                                    background: Rectangle {
                                        color: AppTheme.surfaceMuted
                                        radius: AppTheme.radiusSmall
                                        border.color: parent.activeFocus ? AppTheme.primary : AppTheme.outline
                                    }
                                }

                                SoftButton {
                                    text: qsTr("上移")
                                    implicitHeight: 42
                                    enabled: roundCard.index > 0
                                    onClicked: root.viewModel.moveRound(roundCard.index, roundCard.index - 1)
                                }

                                SoftButton {
                                    text: qsTr("删除")
                                    implicitHeight: 42
                                    destructive: true
                                    onClicked: {
                                        root.pendingRoundIndex = roundCard.index;
                                        root.deletingStep = false;
                                        deleteDialog.open();
                                    }
                                }
                            }

                            TextArea {
                                id: roundSource

                                Layout.fillWidth: true
                                Layout.preferredHeight: 76
                                verticalAlignment: TextEdit.AlignTop
                                text: roundCard.sourceText
                                placeholderText: qsTr("本圈原始文字（可选）")
                                wrapMode: TextEdit.Wrap
                                onActiveFocusChanged: {
                                    if (!activeFocus) {
                                        root.viewModel.updateRound(roundCard.index, roundLabel.text, text);
                                    }
                                }

                                background: Rectangle {
                                    color: AppTheme.surfaceMuted
                                    radius: AppTheme.radiusSmall
                                    border.color: parent.activeFocus ? AppTheme.primary : AppTheme.outline
                                }
                            }

                            Repeater {
                                model: roundCard.steps

                                delegate: SoftCard {
                                    id: stepCard

                                    required property int index
                                    required property var modelData
                                    property bool expanded: !stepCard.modelData.formatValid

                                    Layout.fillWidth: true
                                    fillColor: stepCard.modelData.formatValid ? AppTheme.surfaceMuted : AppTheme.warningSurface
                                    outlineColor: stepCard.modelData.formatValid ? AppTheme.outline : "#EEDDAF"
                                    cornerRadius: AppTheme.radiusMedium
                                    padding: AppTheme.spaceMedium

                                    ColumnLayout {
                                        anchors.fill: parent
                                        spacing: 8

                                        RowLayout {
                                            Layout.fillWidth: true

                                            Label {
                                                Layout.fillWidth: true
                                                text: stepCard.modelData.instruction.trim().length > 0 ? stepCard.modelData.instruction : qsTr("步骤内容为空")
                                                wrapMode: Text.WordWrap
                                                color: stepCard.modelData.formatValid ? AppTheme.textPrimary : AppTheme.warning
                                            }

                                            Label {
                                                visible: !stepCard.modelData.formatValid
                                                text: qsTr("需要检查")
                                                color: AppTheme.warning
                                                font.bold: true
                                            }

                                            SoftButton {
                                                text: stepCard.expanded ? qsTr("收起") : qsTr("编辑")
                                                implicitHeight: 40
                                                onClicked: stepCard.expanded = !stepCard.expanded
                                            }
                                        }

                                        RowLayout {
                                            Layout.fillWidth: true
                                            visible: stepCard.expanded

                                            TextField {
                                                id: instructionField

                                                Layout.fillWidth: true
                                                text: stepCard.modelData.instruction
                                                placeholderText: qsTr("步骤内容")
                                                onEditingFinished: root.viewModel.updateStep(roundCard.index, stepCard.index, text, repeatSpin.value)

                                                background: Rectangle {
                                                    color: AppTheme.surface
                                                    radius: AppTheme.radiusSmall
                                                    border.color: parent.activeFocus ? AppTheme.primary : AppTheme.outline
                                                }
                                            }

                                            SpinBox {
                                                id: repeatSpin

                                                from: 1
                                                to: 999
                                                value: stepCard.modelData.repeatTotal
                                                editable: true
                                                onValueModified: root.viewModel.updateStep(roundCard.index, stepCard.index, instructionField.text, value)
                                            }

                                            SoftButton {
                                                text: qsTr("删除")
                                                implicitHeight: 42
                                                destructive: true
                                                onClicked: {
                                                    root.pendingRoundIndex = roundCard.index;
                                                    root.pendingStepIndex = stepCard.index;
                                                    root.deletingStep = true;
                                                    deleteDialog.open();
                                                }
                                            }
                                        }
                                    }
                                }
                            }

                            SoftButton {
                                Layout.fillWidth: true
                                text: qsTr("添加步骤")
                                onClicked: root.viewModel.addStep(roundCard.index, "", 1)
                            }
                        }
                    }
                }

                SoftButton {
                    Layout.fillWidth: true
                    text: qsTr("添加一圈")
                    onClicked: root.viewModel.addRound(qsTr("R%1").arg(root.viewModel.roundCount + 1), "")
                }
            }
        }

        Label {
            Layout.fillWidth: true
            visible: root.viewModel && root.viewModel.validationPaths.length > 0
            text: qsTr("请检查：%1").arg(root.viewModel.validationPaths.join("、"))
            wrapMode: Text.WordWrap
            color: AppTheme.warning
        }

        RowLayout {
            Layout.fillWidth: true

            SoftButton {
                Layout.fillWidth: true
                text: qsTr("保存草稿")
                enabled: root.viewModel && root.viewModel.canSaveDraft && !root.viewModel.busy
                onClicked: {
                    if (root.viewModel.saveDraft())
                        root.saved();
                }
            }

            PrimaryButton {
                Layout.fillWidth: true
                text: qsTr("保存并设为可制作")
                enabled: root.viewModel && root.viewModel.canSaveReady && !root.viewModel.busy
                onClicked: {
                    if (root.viewModel.saveReady())
                        root.saved();
                }
            }
        }
    }

    ConfirmActionDialog {
        id: deleteDialog

        message: root.deletingStep ? qsTr("确定删除这个步骤吗？") : qsTr("删除一圈会同时删除其中的全部步骤，确定继续吗？")
        confirmText: qsTr("删除")
        onAcceptedAction: {
            if (root.deletingStep) {
                root.viewModel.removeStep(root.pendingRoundIndex, root.pendingStepIndex);
            } else {
                root.viewModel.removeRound(root.pendingRoundIndex);
            }
        }
    }
}
