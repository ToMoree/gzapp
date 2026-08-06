pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    property var viewModel
    signal backRequested
    signal editPreviewRequested

    padding: 20

    ColumnLayout {
        anchors.fill: parent
        spacing: 14

        PageTitle {
            Layout.fillWidth: true
            title: root.viewModel && root.viewModel.hasPreview ? qsTr("检查解析结果") : qsTr("粘贴文字图解")
            subtitle: qsTr("按 R1、R2…识别圈，不理解针法语义")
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
            enabled: root.viewModel && !root.viewModel.hasPreview
            onTextEdited: root.viewModel.changeName(text)
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true

            TextArea {
                placeholderText: qsTr("例如：R1: 6x R2: 6v")
                text: root.viewModel ? root.viewModel.rawText : ""
                enabled: root.viewModel && !root.viewModel.hasPreview
                wrapMode: TextEdit.Wrap
                onTextChanged: {
                    if (activeFocus)
                        root.viewModel.changeRawText(text);
                }
            }
        }

        Frame {
            Layout.fillWidth: true
            visible: root.viewModel && root.viewModel.issueCount > 0

            ColumnLayout {
                anchors.fill: parent

                Label {
                    text: qsTr("需要检查")
                    font.bold: true
                }

                Repeater {
                    model: root.viewModel ? root.viewModel.issues : null

                    delegate: Label {
                        required property string message

                        Layout.fillWidth: true
                        text: "• " + message
                        wrapMode: Text.WordWrap
                        color: "#8a651b"
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Button {
                text: qsTr("重新编辑")
                visible: root.viewModel && root.viewModel.hasPreview
                onClicked: root.viewModel.cancelPreview()
            }

            Item {
                Layout.fillWidth: true
            }

            Button {
                text: qsTr("生成预览")
                visible: root.viewModel && !root.viewModel.hasPreview
                highlighted: true
                onClicked: root.viewModel.parse()
            }

            Button {
                text: qsTr("进入编辑器")
                visible: root.viewModel && root.viewModel.hasPreview
                highlighted: true
                onClicked: {
                    if (root.viewModel.confirmPreview())
                        root.editPreviewRequested();
                }
            }
        }
    }
}
