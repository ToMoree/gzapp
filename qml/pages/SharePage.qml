pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root
    property var viewModel
    property var appBridge
    property string exportStatus
    property var deselectedSteps: ({})
    property int deselectedCount: 0
    property int selectionRevision: 0
    signal backRequested

    function stepKey(roundIndex, stepIndex) { return roundIndex + ":" + stepIndex }
    function stepSelected(roundIndex, stepIndex) {
        const revision = selectionRevision
        return deselectedSteps[stepKey(roundIndex, stepIndex)] !== true
    }
    function setStepSelected(roundIndex, stepIndex, selected) {
        const key = stepKey(roundIndex, stepIndex)
        const next = ({})
        for (const oldKey in deselectedSteps) next[oldKey] = deselectedSteps[oldKey]
        const wasDeselected = next[key] === true
        if (selected) delete next[key]
        else next[key] = true
        if (wasDeselected !== !selected) deselectedCount += selected ? -1 : 1
        deselectedSteps = next
        selectionRevision++
    }
    function resetSelection() {
        deselectedSteps = ({})
        deselectedCount = 0
        selectionRevision++
        exportStatus = ""
    }
    onVisibleChanged: if (visible) resetSelection()
    background: Rectangle { color: AppTheme.canvas }
    header: ToolBar { implicitHeight: 58; background: Rectangle { color: AppTheme.canvas; border.color: AppTheme.outline } RowLayout { anchors.fill: parent; Button { implicitWidth: 48; implicitHeight: 48; icon.source: "../assets/icons/back.svg"; Accessible.name: qsTr("返回图解详情"); flat: true; onClicked: root.backRequested() } Label { Layout.fillWidth: true; text: qsTr("分享长图"); horizontalAlignment: Text.AlignHCenter; font.weight: Font.DemiBold; color: AppTheme.textPrimary } Item { Layout.preferredWidth: 48 } } }
    ColumnLayout {
        anchors.fill: parent; anchors.margins: 20; spacing: 14
        Label { text: qsTr("选择要分享的步骤"); color: AppTheme.textPrimary; font.weight: Font.DemiBold }
        ScrollView {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(150, selectorColumn.implicitHeight + 8)
            clip: true
            ColumnLayout {
                id: selectorColumn
                width: parent.width
                spacing: 2
                Repeater {
                    model: root.viewModel ? root.viewModel.rounds : null
                    delegate: ColumnLayout {
                        id: selectorRound
                        required property int index
                        required property string label
                        required property var steps
                        Layout.fillWidth: true
                        spacing: 0
                        Repeater {
                            model: selectorRound.steps
                            delegate: CheckBox {
                                id: selectorStep
                                required property int index
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: 48
                                checked: root.stepSelected(selectorRound.index, selectorStep.index)
                                text: selectorRound.label + " · " + selectorStep.modelData.instruction
                                onToggled: root.setStepSelected(selectorRound.index, selectorStep.index, checked)
                            }
                        }
                    }
                }
            }
        }
        ScrollView {
            id: sharePreview
            Layout.fillWidth: true; Layout.fillHeight: true
            Rectangle {
                id: sharePaper
                width: Math.max(1, sharePreview.availableWidth)
                implicitHeight: paperColumn.implicitHeight + 32
                color: "#FFFEFC"; radius: 18
                ColumnLayout {
                    id: paperColumn
                    x: 16; y: 16; width: Math.max(1, parent.width - 32); spacing: 10
                    TextureCover { Layout.fillWidth: true; Layout.preferredHeight: 150; tint: "#BD7D78"; imageSource: root.viewModel ? root.viewModel.exampleImageUrl : "" }
                    Label { text: qsTr("GZAPP PATTERN"); color: AppTheme.primaryDark; font.pixelSize: 9; font.letterSpacing: 1.5 }
                    Label { Layout.fillWidth: true; text: root.viewModel ? root.viewModel.name : ""; font.family: "STSong"; font.pixelSize: 27; font.weight: Font.DemiBold; color: AppTheme.textPrimary }
                    Label { Layout.fillWidth: true; visible: root.viewModel && (root.viewModel.yarnName.length > 0 || root.viewModel.hookSize.length > 0); text: [root.viewModel ? root.viewModel.yarnName : "", root.viewModel ? root.viewModel.hookSize : ""].filter(v => v.length > 0).join(" · "); color: AppTheme.textSecondary; font.pixelSize: 11 }
                    RowLayout {
                        Layout.fillWidth: true
                        visible: root.viewModel && root.viewModel.yarnColors.length > 0
                        spacing: 5
                        Repeater { model: root.viewModel ? root.viewModel.yarnColors : []; delegate: Rectangle { required property string modelData; width: 18; height: 18; radius: 9; color: modelData; border.color: Qt.darker(color, 1.15) } }
                        Item { Layout.fillWidth: true }
                    }
                    Label { Layout.fillWidth: true; visible: root.viewModel && root.viewModel.notes.length > 0; text: root.viewModel ? root.viewModel.notes : ""; wrapMode: Text.WordWrap; color: AppTheme.textSecondary; font.pixelSize: 11 }
                    Repeater {
                        model: root.viewModel ? root.viewModel.rounds : null
                        delegate: ColumnLayout {
                            id: shareRound
                            required property int index
                            required property string label
                            required property var steps
                            Layout.fillWidth: true
                            Repeater {
                                model: shareRound.steps
                                delegate: RowLayout {
                                    id: shareStep
                                    required property int index
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: visible ? Math.max(32, instructionLabel.implicitHeight + 8) : 0
                                    visible: root.stepSelected(shareRound.index, shareStep.index)
                                    Label { Layout.preferredWidth: 34; text: shareRound.label; color: AppTheme.primaryDark; font.weight: Font.DemiBold; font.pixelSize: 10 }
                                    Label { id: instructionLabel; Layout.fillWidth: true; text: shareStep.modelData.instruction; wrapMode: Text.WordWrap; color: AppTheme.textPrimary; font.pixelSize: 12 }
                                }
                            }
                        }
                    }
                    Label { Layout.fillWidth: true; text: qsTr("由 gzapp 整理"); horizontalAlignment: Text.AlignRight; color: AppTheme.textSecondary; font.pixelSize: 9 }
                }
            }
        }
        Label { Layout.fillWidth: true; text: root.exportStatus.length > 0 ? root.exportStatus : qsTr("默认生成单张长图，可保存后分享到其他应用。"); wrapMode: Text.WordWrap; color: root.exportStatus.length > 0 ? AppTheme.primaryDark : AppTheme.textSecondary; font.pixelSize: 11 }
        PrimaryButton {
            Layout.fillWidth: true
            text: qsTr("生成并分享")
            enabled: root.viewModel && root.viewModel.stepCount > root.deselectedCount
            onClicked: {
                const path = root.appBridge ? root.appBridge.createShareImagePath() : ""
                if (path.length === 0) { root.exportStatus = qsTr("无法创建分享文件"); return }
                sharePaper.grabToImage(function(result) {
                    if (!result.saveToFile(path)) { root.exportStatus = qsTr("长图生成失败，请重试"); return }
                    root.exportStatus = root.appBridge.shareImage(path) ? qsTr("长图已生成") : qsTr("长图已生成，但无法打开分享面板")
                }, Qt.size(1080, Math.ceil(1080 * sharePaper.height / sharePaper.width)))
            }
        }
    }
}
