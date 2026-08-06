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

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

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
            placeholderText: qsTr("图解名称")
            text: root.viewModel ? root.viewModel.name : ""
            onTextEdited: root.viewModel.changeName(text)
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth

            ColumnLayout {
                width: parent.width
                spacing: 12

                Repeater {
                    model: root.viewModel ? root.viewModel.rounds : null

                    delegate: Frame {
                        id: roundCard

                        required property int index
                        required property string label
                        required property string sourceText
                        required property var steps

                        Layout.fillWidth: true

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 10

                            RowLayout {
                                Layout.fillWidth: true

                                TextField {
                                    id: roundLabel

                                    Layout.fillWidth: true
                                    text: roundCard.label
                                    placeholderText: qsTr("圈标题，例如 R1")
                                    onEditingFinished: root.viewModel.updateRound(roundCard.index, text, roundSource.text)
                                }

                                ToolButton {
                                    text: qsTr("上移")
                                    enabled: roundCard.index > 0
                                    onClicked: root.viewModel.moveRound(roundCard.index, roundCard.index - 1)
                                }

                                ToolButton {
                                    text: qsTr("删除")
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
                                text: roundCard.sourceText
                                placeholderText: qsTr("本圈原始文字（可选）")
                                wrapMode: TextEdit.Wrap
                                onActiveFocusChanged: {
                                    if (!activeFocus) {
                                        root.viewModel.updateRound(roundCard.index, roundLabel.text, text);
                                    }
                                }
                            }

                            Repeater {
                                model: roundCard.steps

                                delegate: RowLayout {
                                    id: stepRow

                                    required property int index
                                    required property var modelData

                                    Layout.fillWidth: true

                                    TextField {
                                        id: instructionField

                                        Layout.fillWidth: true
                                        text: stepRow.modelData.instruction
                                        placeholderText: qsTr("步骤内容")
                                        onEditingFinished: root.viewModel.updateStep(roundCard.index, stepRow.index, text, repeatSpin.value)
                                    }

                                    SpinBox {
                                        id: repeatSpin

                                        from: 1
                                        to: 999
                                        value: stepRow.modelData.repeatTotal
                                        editable: true
                                        onValueModified: root.viewModel.updateStep(roundCard.index, stepRow.index, instructionField.text, value)
                                    }

                                    ToolButton {
                                        text: qsTr("删除")
                                        onClicked: {
                                            root.pendingRoundIndex = roundCard.index;
                                            root.pendingStepIndex = stepRow.index;
                                            root.deletingStep = true;
                                            deleteDialog.open();
                                        }
                                    }
                                }
                            }

                            Button {
                                Layout.fillWidth: true
                                text: qsTr("添加步骤")
                                onClicked: root.viewModel.addStep(roundCard.index, "", 1)
                            }
                        }
                    }
                }

                Button {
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
            color: "#8a651b"
        }

        RowLayout {
            Layout.fillWidth: true

            Button {
                Layout.fillWidth: true
                text: qsTr("保存草稿")
                enabled: root.viewModel && root.viewModel.canSaveDraft && !root.viewModel.busy
                onClicked: {
                    if (root.viewModel.saveDraft())
                        root.saved();
                }
            }

            Button {
                Layout.fillWidth: true
                text: qsTr("保存并设为可制作")
                enabled: root.viewModel && root.viewModel.canSaveReady && !root.viewModel.busy
                highlighted: true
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
