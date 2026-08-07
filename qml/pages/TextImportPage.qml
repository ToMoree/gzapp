pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    property var viewModel
    signal backRequested
    signal formatChecked

    padding: 20
    background: Rectangle {
        color: AppTheme.canvas
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: AppTheme.spaceMedium

        PageTitle {
            Layout.fillWidth: true
            title: qsTr("粘贴文字图解")
            subtitle: qsTr("支持 R1、Rnd1、R6-R10 和行首数字编号")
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

            TextArea {
                padding: 16
                placeholderText: qsTr("例如：R1: 6x R2: 6v")
                text: root.viewModel ? root.viewModel.rawText : ""
                wrapMode: TextEdit.Wrap
                onTextChanged: {
                    if (activeFocus)
                        root.viewModel.changeRawText(text);
                }

                background: Rectangle {
                    color: AppTheme.surface
                    radius: AppTheme.radiusLarge
                    border.color: parent.activeFocus ? AppTheme.primary : AppTheme.outline
                    border.width: parent.activeFocus ? 2 : 1
                }
            }
        }

        SoftCard {
            Layout.fillWidth: true
            visible: root.viewModel && root.viewModel.issueCount > 0
            fillColor: AppTheme.warningSurface
            outlineColor: "#EEDDAF"
            cornerRadius: AppTheme.radiusMedium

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
                        color: AppTheme.warning
                    }
                }
            }
        }

        PrimaryButton {
            Layout.fillWidth: true
            text: qsTr("格式检查")
            onClicked: {
                if (root.viewModel.parse() && root.viewModel.confirmPreview())
                    root.formatChecked();
            }
        }
    }
}
