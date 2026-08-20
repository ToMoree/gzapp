import QtQuick
import QtQuick.Controls
import QtQuick.Effects
import QtQuick.Layouts

Page {
    id: root

    signal backRequested
    signal pasteTextRequested
    signal imageRecognitionRequested
    signal stepByStepRequested

    padding: AppTheme.spaceLarge
    background: Rectangle {
        color: AppTheme.canvas
    }

    component CreateMethodCard: AbstractButton {
        id: card

        required property url iconSource
        required property string description

        Layout.fillWidth: true
        Layout.preferredHeight: Math.max(112, contentRow.implicitHeight + 40)
        Accessible.name: card.text + qsTr("，") + card.description

        contentItem: RowLayout {
            id: contentRow
            spacing: AppTheme.spaceMedium

            Rectangle {
                Layout.preferredWidth: 52
                Layout.preferredHeight: 52
                radius: AppTheme.radiusMedium
                color: AppTheme.surfaceAccent

                Image {
                    anchors.centerIn: parent
                    width: 24
                    height: 24
                    source: card.iconSource
                    sourceSize: Qt.size(24, 24)
                    fillMode: Image.PreserveAspectFit
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Label {
                    Layout.fillWidth: true
                    text: card.text
                    color: AppTheme.textPrimary
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                    wrapMode: Text.WordWrap
                }

                Label {
                    Layout.fillWidth: true
                    text: card.description
                    color: AppTheme.textSecondary
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            Image {
                Layout.preferredWidth: 24
                Layout.preferredHeight: 24
                source: "../assets/icons/chevron.svg"
                sourceSize: Qt.size(24, 24)
                fillMode: Image.PreserveAspectFit
            }
        }

        background: Item {
            RectangularShadow {
                anchors.fill: methodSurface
                color: AppTheme.shadow
                opacity: card.down ? AppTheme.cardShadowOpacity * 0.6 : AppTheme.cardShadowOpacity
                offset.y: card.down ? 2 : AppTheme.shadowOffsetY
                radius: AppTheme.radiusMedium
                blur: card.down ? 9 : AppTheme.shadowBlur
                spread: -2
                cached: true
            }

            Rectangle {
                id: methodSurface

                anchors.fill: parent
                radius: AppTheme.radiusMedium
                color: card.down ? AppTheme.surfaceAccent : AppTheme.surface
                border.width: 1
                border.color: AppTheme.outline
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: AppTheme.spaceLarge

        PageTitle {
            Layout.fillWidth: true
            title: qsTr("新建图解")
            subtitle: ""
            onBackRequested: root.backRequested()
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true

            ColumnLayout {
                width: Math.min(parent.width, 520)
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: AppTheme.spaceMedium

                CreateMethodCard {
                    text: qsTr("粘贴文本")
                    description: qsTr("一次粘贴完整图解，自动拆分步骤")
                    iconSource: "../assets/icons/text.svg"
                    onClicked: root.pasteTextRequested()
                }

                CreateMethodCard {
                    text: qsTr("按步骤新建")
                    description: qsTr("从空白开始，逐条建立图解")
                    iconSource: "../assets/icons/plus.svg"
                    onClicked: root.stepByStepRequested()
                }

                CreateMethodCard {
                    text: qsTr("图片识别")
                    description: qsTr("从照片中识别文字，再人工复查")
                    iconSource: "../assets/icons/image.svg"
                    onClicked: root.imageRecognitionRequested()
                }
            }
        }
    }
}
