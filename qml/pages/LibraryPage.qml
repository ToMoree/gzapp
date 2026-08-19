pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root
    property var viewModel
    signal createRequested
    signal detailRequested(string patternId, string name, string hookSize, string yarnName, var yarnColors, string notes)

    background: Rectangle { color: AppTheme.canvas }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label { text: qsTr("图解库"); font.family: "STSong"; font.pixelSize: 28; font.weight: Font.DemiBold; color: AppTheme.textPrimary }
                Label { text: qsTr("PATTERN LIBRARY"); font.pixelSize: 10; font.letterSpacing: 1.6; color: AppTheme.primaryDark }
            }
            Button { implicitWidth: 48; implicitHeight: 48; icon.source: "../assets/icons/plus.svg"; Accessible.name: qsTr("新建图解"); onClicked: root.createRequested(); background: Rectangle { radius: 24; color: AppTheme.primaryDark } }
        }

        SoftCard {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.viewModel && root.viewModel.patternCount === 0
            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(parent.width - 32, 280)
                spacing: 10
                TextureCover { Layout.alignment: Qt.AlignHCenter; Layout.preferredWidth: 112; Layout.preferredHeight: 82; tint: "#A89BBC" }
                Label { Layout.fillWidth: true; text: qsTr("图解库还是空的"); horizontalAlignment: Text.AlignHCenter; font.pixelSize: 20; font.weight: Font.DemiBold; color: AppTheme.textPrimary }
                Label { Layout.fillWidth: true; text: qsTr("新建或导入第一份图解，未上传封面时会使用随机彩色纹理。"); horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; color: AppTheme.textSecondary }
                PrimaryButton { Layout.alignment: Qt.AlignHCenter; text: qsTr("新建图解"); onClicked: root.createRequested() }
            }
        }

        GridView {
            id: grid
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.viewModel && root.viewModel.patternCount > 0
            clip: true
            cellWidth: width >= 620 ? width / 3 : width / 2
            cellHeight: 226
            model: root.viewModel ? root.viewModel.patterns : null

            delegate: Item {
                id: card
                required property int index
                required property string patternId
                required property string name
                required property string hookSize
                required property string yarnName
                required property var yarnColors
                required property string notes
                required property url coverUrl
                required property double updatedAt
                width: grid.cellWidth
                height: grid.cellHeight

                SoftCard {
                    id: cardSurface
                    anchors.fill: parent
                    anchors.margins: 6
                    padding: 0
                    verticalPadding: 0
                    clip: true
                    Item {
                        id: coverViewport
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        height: 134
                        clip: true

                        TextureCover {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            height: coverViewport.height + cardSurface.cornerRadius
                            radius: cardSurface.cornerRadius
                            imageSource: card.coverUrl
                            tint: ["#81986B", "#C5A474", "#A89BBC", "#BD7D78"][card.index % 4]
                        }
                    }
                    ColumnLayout {
                        anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                        anchors.margins: 12
                        spacing: 4
                        Label { Layout.fillWidth: true; text: card.name; elide: Text.ElideRight; font.pixelSize: 16; font.weight: Font.DemiBold; color: AppTheme.textPrimary }
                        RowLayout {
                            Layout.fillWidth: true
                            visible: card.yarnColors.length > 0 || card.yarnName.length > 0 || card.hookSize.length > 0
                            spacing: 4
                            Repeater { model: card.yarnColors.slice(0, 3); delegate: Rectangle { required property string modelData; width: 12; height: 12; radius: 6; color: modelData; border.color: Qt.darker(color, 1.15) } }
                            Label { Layout.fillWidth: true; text: [card.yarnName, card.hookSize].filter(v => v.length > 0).join(" · "); elide: Text.ElideRight; color: AppTheme.textSecondary; font.pixelSize: 10 }
                        }
                        Label { text: qsTr("修改于 %1").arg(Qt.formatDate(new Date(card.updatedAt), "MM-dd")); color: AppTheme.primaryDark; font.pixelSize: 10 }
                    }
                    TapHandler { onTapped: root.detailRequested(card.patternId, card.name, card.hookSize, card.yarnName, card.yarnColors, card.notes) }
                }
            }
        }
    }
}
