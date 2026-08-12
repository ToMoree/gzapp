import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

Page {
    id: root
    property var viewModel
    signal backRequested
    signal textAccepted(string text)

    padding: 20
    background: Rectangle { color: AppTheme.canvas }

    FileDialog {
        id: imageDialog
        title: qsTr("选择包含图解文字的图片")
        nameFilters: [qsTr("图片 (*.png *.jpg *.jpeg *.bmp *.webp)")]
        onAccepted: {
            root.viewModel.selectImage(selectedFile)
            cropper.resetCrop()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: AppTheme.spaceMedium

        PageTitle {
            Layout.fillWidth: true
            title: qsTr("图片文字识别")
            subtitle: qsTr("图片只在本机处理")
            onBackRequested: root.backRequested()
        }

        ErrorBanner {
            Layout.fillWidth: true
            visible: root.viewModel.errorMessage.length > 0
            message: root.viewModel.errorMessage
        }

        SoftButton {
            Layout.fillWidth: true
            text: root.viewModel.imageUrl.toString().length > 0 ? qsTr("重新选择图片") : qsTr("选择图片")
            enabled: !root.viewModel.busy
            onClicked: {
                if (Qt.platform.os === "android") {
                    if (root.viewModel.openImagePicker())
                        cropper.resetCrop()
                } else {
                    imageDialog.open()
                }
            }
        }

        ImageCropper {
            id: cropper
            Layout.fillWidth: true
            Layout.preferredHeight: root.viewModel.imageUrl.toString().length > 0 ? 260 : 0
            source: root.viewModel.imageUrl
            visible: Layout.preferredHeight > 0
        }

        SoftButton {
            Layout.alignment: Qt.AlignRight
            text: qsTr("重置为整张图片")
            visible: cropper.visible
            enabled: !root.viewModel.busy
            onClicked: cropper.resetCrop()
        }

        PrimaryButton {
            Layout.fillWidth: true
            text: root.viewModel.busy ? qsTr("正在识别…") : qsTr("识别选中区域")
            enabled: !root.viewModel.busy && root.viewModel.imageUrl.toString().length > 0
            onClicked: root.viewModel.recognize(cropper.cropX, cropper.cropY,
                                                cropper.cropWidth, cropper.cropHeight)
        }

        BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            running: root.viewModel.busy
            visible: running
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 100
            visible: root.viewModel.recognizedText.length > 0
            clip: true
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical.policy: ScrollBar.AsNeeded

            TextArea {
                width: parent.availableWidth
                placeholderText: qsTr("识别结果可在这里修改")
                wrapMode: TextEdit.Wrap
                text: root.viewModel.recognizedText
                onTextChanged: if (activeFocus) root.viewModel.changeRecognizedText(text)
            }
        }

        PrimaryButton {
            Layout.fillWidth: true
            text: qsTr("使用这段文字")
            visible: root.viewModel.recognizedText.trim().length > 0
            enabled: !root.viewModel.busy
            onClicked: root.textAccepted(root.viewModel.recognizedText)
        }
    }
}
