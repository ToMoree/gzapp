pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

Page {
    id: root
    property var viewModel
    property int pendingRoundIndex: -1
    property int pendingStepIndex: -1
    signal backRequested
    signal saved(string patternId)
    signal savedAndStart(string patternId)
    background: Rectangle {
        color: AppTheme.canvas
    }

    FileDialog {
        id: exampleImageDialog
        title: qsTr("选择示例图片")
        nameFilters: [qsTr("图片 (*.png *.jpg *.jpeg *.bmp *.webp)")]
        onAccepted: root.viewModel.selectExampleImage(selectedFile)
    }

    ColorDialog {
        id: colorDialog
        title: qsTr("选择线色")
        onAccepted: {
            const colors = root.viewModel.yarnColors.slice();
            colors.push(selectedColor.toString());
            root.viewModel.changeYarnColors(colors);
        }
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
                Accessible.name: qsTr("返回")
                flat: true
                onClicked: root.backRequested()
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("步骤编辑器")
                horizontalAlignment: Text.AlignHCenter
                font.weight: Font.DemiBold
                color: AppTheme.textPrimary
            }
            Item {
                Layout.preferredWidth: 48
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            ColumnLayout {
                width: parent.width
                spacing: 16
                Item {
                    Layout.preferredHeight: 2
                }
                ErrorBanner {
                    Layout.fillWidth: true
                    Layout.leftMargin: 18
                    Layout.rightMargin: 18
                    message: root.viewModel ? root.viewModel.errorMessage : ""
                    onDismissed: root.viewModel.clearError()
                }
                SoftCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: 18
                    Layout.rightMargin: 18
                    elevated: true
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 10
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("图解主题信息")
                                font.family: "STSong"
                                font.pixelSize: 18
                                font.weight: Font.DemiBold
                                color: AppTheme.textPrimary
                            }
                            Label {
                                text: qsTr("名称必填，其余选填")
                                color: AppTheme.textSecondary
                                font.pixelSize: 9
                            }
                        }
                        Label {
                            text: qsTr("名称 *")
                            color: AppTheme.textPrimary
                            font.weight: Font.DemiBold
                        }
                        TextField {
                            Layout.fillWidth: true
                            text: root.viewModel ? root.viewModel.name : ""
                            placeholderText: qsTr("例如：水獭宝宝")
                            onTextEdited: root.viewModel.changeName(text)
                        }
                        Label {
                            text: qsTr("示例图片")
                            color: AppTheme.textPrimary
                            font.weight: Font.DemiBold
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 150
                            radius: 14
                            color: AppTheme.surfaceMuted
                            border.color: AppTheme.outline
                            clip: true
                            TextureCover {
                                anchors.fill: parent
                                visible: root.viewModel && root.viewModel.exampleImageUrl.toString().length > 0
                                imageSource: root.viewModel ? root.viewModel.exampleImageUrl : ""
                            }
                            ColumnLayout {
                                anchors.centerIn: parent
                                visible: !root.viewModel || root.viewModel.exampleImageUrl.toString().length === 0
                                spacing: 6
                                Image {
                                    Layout.alignment: Qt.AlignHCenter
                                    source: "../assets/icons/plus.svg"
                                    sourceSize.width: 30
                                    sourceSize.height: 30
                                }
                                Label {
                                    text: qsTr("添加示例图片")
                                    color: AppTheme.primaryDark
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: qsTr("图片会保存到 App 私有目录")
                                    color: AppTheme.textSecondary
                                    font.pixelSize: 10
                                }
                            }
                            TapHandler {
                                enabled: !root.viewModel || root.viewModel.exampleImageUrl.toString().length === 0
                                onTapped: (Qt.platform.os === "android" ? root.viewModel.openExampleImagePicker() : exampleImageDialog.open())
                            }
                            Row {
                                anchors.right: parent.right
                                anchors.bottom: parent.bottom
                                anchors.margins: 8
                                spacing: 6
                                visible: root.viewModel && root.viewModel.exampleImageUrl.toString().length > 0
                                SoftButton {
                                    text: qsTr("更换")
                                    onClicked: (Qt.platform.os === "android" ? root.viewModel.openExampleImagePicker() : exampleImageDialog.open())
                                }
                                SoftButton {
                                    text: qsTr("移除")
                                    destructive: true
                                    onClicked: removeImageDialog.open()
                                }
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            ColumnLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: qsTr("钩针")
                                    color: AppTheme.textPrimary
                                }
                                TextField {
                                    Layout.fillWidth: true
                                    text: root.viewModel ? root.viewModel.hookSize : ""
                                    placeholderText: qsTr("例如 3.5mm")
                                    onTextEdited: root.viewModel.changeHookSize(text)
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: qsTr("线名")
                                    color: AppTheme.textPrimary
                                }
                                TextField {
                                    Layout.fillWidth: true
                                    text: root.viewModel ? root.viewModel.yarnName : ""
                                    placeholderText: qsTr("例如 棉线")
                                    onTextEdited: root.viewModel.changeYarnName(text)
                                }
                            }
                        }
                        Label {
                            text: qsTr("线色")
                            color: AppTheme.textPrimary
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Repeater {
                                model: root.viewModel ? root.viewModel.yarnColors : []
                                delegate: Rectangle {
                                    id: colorSwatch
                                    required property int index
                                    required property string modelData
                                    width: 30
                                    height: 30
                                    radius: 15
                                    color: modelData
                                    border.color: Qt.darker(color, 1.2)
                                    TapHandler {
                                        onTapped: {
                                            const colors = root.viewModel.yarnColors.slice();
                                            colors.splice(colorSwatch.index, 1);
                                            root.viewModel.changeYarnColors(colors);
                                        }
                                    }
                                }
                            }
                            Button {
                                implicitWidth: 48
                                implicitHeight: 48
                                icon.source: "../assets/icons/plus.svg"
                                Accessible.name: qsTr("添加线色")
                                flat: true
                                onClicked: colorDialog.open()
                            }
                            Item {
                                Layout.fillWidth: true
                            }
                        }
                        Label {
                            text: qsTr("备注")
                            color: AppTheme.textPrimary
                        }
                        TextArea {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 76
                            text: root.viewModel ? root.viewModel.notes : ""
                            placeholderText: qsTr("针法、用线提醒或制作说明")
                            wrapMode: TextEdit.Wrap
                            onTextChanged: if (activeFocus)
                                root.viewModel.changeNotes(text)
                        }
                    }
                }
                Label {
                    Layout.leftMargin: 20
                    text: qsTr("步骤信息")
                    font.family: "STSong"
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                    color: AppTheme.textPrimary
                }
                Repeater {
                    model: root.viewModel ? root.viewModel.rounds : null
                    delegate: SoftCard {
                        id: roundCard
                        required property int index
                        required property string label
                        required property string sourceText
                        required property var steps
                        Layout.fillWidth: true
                        Layout.leftMargin: 18
                        Layout.rightMargin: 18
                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 9
                            RowLayout {
                                Layout.fillWidth: true
                                TextField {
                                    id: roundLabel
                                    Layout.fillWidth: true
                                    text: roundCard.label
                                    placeholderText: qsTr("圈标题，例如 R1")
                                    onEditingFinished: root.viewModel.updateRound(roundCard.index, text, roundCard.sourceText)
                                }
                                SoftButton {
                                    text: qsTr("删除圈")
                                    destructive: true
                                    onClicked: {
                                        root.pendingRoundIndex = roundCard.index;
                                        root.pendingStepIndex = -1;
                                        deleteDialog.open();
                                    }
                                }
                            }
                            Repeater {
                                model: roundCard.steps
                                delegate: Rectangle {
                                    id: stepRow
                                    required property int index
                                    required property var modelData
                                    Layout.fillWidth: true
                                    implicitHeight: stepColumn.implicitHeight + 20
                                    radius: 12
                                    color: modelData.formatValid ? AppTheme.surfaceMuted : AppTheme.dangerSurface
                                    border.color: modelData.formatValid ? AppTheme.outline : AppTheme.danger
                                    ColumnLayout {
                                        id: stepColumn
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.top: parent.top
                                        anchors.margins: 10
                                        spacing: 5
                                        RowLayout {
                                            Layout.fillWidth: true
                                            Label {
                                                text: stepRow.index + 1
                                                color: AppTheme.primaryDark
                                                font.weight: Font.DemiBold
                                            }
                                            TextField {
                                                id: instructionField
                                                Layout.fillWidth: true
                                                text: stepRow.modelData.instruction
                                                placeholderText: qsTr("输入步骤")
                                                onEditingFinished: root.viewModel.updateStep(roundCard.index, stepRow.index, text, repeatBox.value)
                                            }
                                            SpinBox {
                                                id: repeatBox
                                                from: 1
                                                to: 999
                                                value: stepRow.modelData.repeatTotal
                                                editable: true
                                                onValueModified: root.viewModel.updateStep(roundCard.index, stepRow.index, instructionField.text, value)
                                            }
                                            Button {
                                                implicitWidth: 48
                                                implicitHeight: 48
                                                icon.source: "../assets/icons/delete.svg"
                                                Accessible.name: qsTr("删除步骤")
                                                flat: true
                                                onClicked: {
                                                    root.pendingRoundIndex = roundCard.index;
                                                    root.pendingStepIndex = stepRow.index;
                                                    deleteDialog.open();
                                                }
                                            }
                                        }
                                        Label {
                                            visible: !stepRow.modelData.formatValid
                                            text: qsTr("步骤内容不符合规则，请补充后再保存")
                                            color: AppTheme.danger
                                            font.pixelSize: 10
                                        }
                                    }
                                }
                            }
                            SoftButton {
                                Layout.fillWidth: true
                                text: qsTr("＋ 添加步骤")
                                onClicked: root.viewModel.addStep(roundCard.index, "", 1)
                            }
                        }
                    }
                }
                SoftButton {
                    Layout.fillWidth: true
                    Layout.leftMargin: 18
                    Layout.rightMargin: 18
                    Layout.bottomMargin: 18
                    text: qsTr("添加一圈")
                    onClicked: root.viewModel.addRound(qsTr("R%1").arg(root.viewModel.roundCount + 1), "")
                }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 78
            color: AppTheme.surface
            border.color: AppTheme.outline
            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8
                SoftButton {
                    Layout.fillWidth: true
                    text: qsTr("仅保存")
                    enabled: root.viewModel && root.viewModel.canSaveDraft && !root.viewModel.busy
                    onClicked: {
                        const ok = root.viewModel.canSaveReady ? root.viewModel.saveReady() : root.viewModel.saveDraft();
                        if (ok)
                            root.saved(root.viewModel.patternId);
                    }
                }
                PrimaryButton {
                    Layout.fillWidth: true
                    text: qsTr("保存并开始制作")
                    enabled: root.viewModel && root.viewModel.canSaveReady && !root.viewModel.busy
                    onClicked: if (root.viewModel.saveReady())
                        root.savedAndStart(root.viewModel.patternId)
                }
            }
        }
    }
    ConfirmActionDialog {
        id: removeImageDialog
        message: qsTr("确定移除示例图片吗？")
        confirmText: qsTr("移除")
        onAcceptedAction: root.viewModel.clearExampleImage()
    }
    ConfirmActionDialog {
        id: deleteDialog
        message: root.pendingStepIndex >= 0 ? qsTr("确定删除这个步骤吗？") : qsTr("删除整圈会同时删除其中步骤，确定继续吗？")
        confirmText: qsTr("删除")
        onAcceptedAction: root.pendingStepIndex >= 0 ? root.viewModel.removeStep(root.pendingRoundIndex, root.pendingStepIndex) : root.viewModel.removeRound(root.pendingRoundIndex)
    }
}
