pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Effects
import QtQuick.Layouts

Page {
    id: root

    property var viewModel
    readonly property var libraryModel: root.viewModel ? root.viewModel.libraryPatterns : null

    signal createRequested
    signal detailRequested(string patternId, string name, string hookSize, string yarnName, var yarnColors, string notes)

    background: Rectangle {
        color: AppTheme.canvas
    }

    component FilterTab: AbstractButton {
        id: tab

        required property int tabIndex
        required property int itemCount

        implicitWidth: Math.max(62, contentRow.implicitWidth + 5)
        implicitHeight: 44
        padding: 2
        Accessible.name: tab.text + qsTr("，%1 个图解").arg(tab.itemCount)

        contentItem: Item {
            implicitWidth: contentRow.implicitWidth
            implicitHeight: contentRow.implicitHeight

            Row {
                id: contentRow
                anchors.centerIn: parent
                spacing: 4

                Label {
                    text: tab.text
                    color: tab.checked ? AppTheme.primaryDark : AppTheme.textSecondary
                    font.pixelSize: 14
                    font.weight: tab.checked ? Font.DemiBold : Font.Normal
                }

                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: tab.itemCount
                    color: tab.checked ? AppTheme.primaryDark : AppTheme.textSecondary
                    font.pixelSize: 11
                }
            }
        }

        background: Item {
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 2
                radius: 1
                color: AppTheme.primaryDark
                visible: tab.checked
            }
        }

        checkable: false
        checked: root.libraryModel ? root.libraryModel.filterIndex === tab.tabIndex : tab.tabIndex === 0
        onClicked: {
            if (root.libraryModel)
                root.libraryModel.filterIndex = tab.tabIndex;
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 10

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(titleBlock.implicitHeight, createButton.implicitHeight)

            Column {
                id: titleBlock

                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Label {
                    text: qsTr("PATTERNS")
                    font.pixelSize: 10
                    font.letterSpacing: 1.6
                    color: AppTheme.primaryDark
                }

                Label {
                    text: qsTr("图解库")
                    font.family: "STSong"
                    font.pixelSize: 28
                    font.weight: Font.DemiBold
                    color: AppTheme.textPrimary
                }
            }

            Button {
                id: createButton

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                implicitWidth: 48
                implicitHeight: 48
                leftPadding: 0
                rightPadding: 0
                topPadding: 0
                bottomPadding: 0
                leftInset: 0
                rightInset: 0
                topInset: 0
                bottomInset: 0

                Accessible.name: qsTr("新建图解")
                onClicked: root.createRequested()

                contentItem: Item {
                    Image {
                        anchors.centerIn: parent
                        width: 24
                        height: 24
                        source: "../assets/icons/plus-light.svg"
                        sourceSize: Qt.size(width, height)
                        fillMode: Image.PreserveAspectFit
                    }
                }

                background: Item {
                    RectangularShadow {
                        anchors.fill: createSurface
                        color: AppTheme.shadow
                        opacity: createButton.down ? AppTheme.cardShadowOpacity : AppTheme.actionShadowOpacity
                        offset.y: createButton.down ? 2 : AppTheme.shadowOffsetY
                        radius: 24
                        blur: createButton.down ? 9 : AppTheme.shadowBlur
                        spread: -2
                        cached: true
                    }

                    Rectangle {
                        id: createSurface

                        anchors.fill: parent
                        radius: 24
                        color: createButton.down ? AppTheme.primary : AppTheme.primaryDark
                    }
                }
            }
        }

        TextField {
            id: searchField

            Layout.fillWidth: true
            Layout.preferredHeight: 48
            leftPadding: 44
            rightPadding: 14
            placeholderText: qsTr("搜索名称或针法")
            color: AppTheme.textPrimary
            selectByMouse: true
            Accessible.name: qsTr("搜索图解名称或针法")
            onTextEdited: {
                if (root.libraryModel)
                    root.libraryModel.searchText = searchField.text;
            }

            Component.onCompleted: {
                if (root.libraryModel)
                    searchField.text = root.libraryModel.searchText;
            }

            background: Rectangle {
                radius: AppTheme.radiusSmall
                color: AppTheme.surface
                border.width: searchField.activeFocus ? 2 : 1
                border.color: searchField.activeFocus ? AppTheme.primaryDark : AppTheme.outline
            }

            Image {
                anchors.left: parent.left
                anchors.leftMargin: 14
                anchors.verticalCenter: parent.verticalCenter
                width: 18
                height: 18
                source: "../assets/icons/search.svg"
                sourceSize: Qt.size(18, 18)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            FilterTab {
                tabIndex: 0
                itemCount: root.libraryModel ? root.libraryModel.allCount : 0
                text: qsTr("全部")
            }

            FilterTab {
                tabIndex: 1
                itemCount: root.libraryModel ? root.libraryModel.inProgressCount : 0
                text: qsTr("进行中")
            }

            FilterTab {
                tabIndex: 2
                itemCount: root.libraryModel ? root.libraryModel.completedCount : 0
                text: qsTr("已完成")
            }

            Item {
                Layout.fillWidth: true
            }
        }

        SoftCard {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.viewModel && root.viewModel.patternCount === 0
            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(parent.width - 32, 280)
                spacing: 10
                TextureCover {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 112
                    Layout.preferredHeight: 82
                    tint: "#A89BBC"
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("图解库还是空的")
                    horizontalAlignment: Text.AlignHCenter
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                    color: AppTheme.textPrimary
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("新建或导入第一份图解，未上传封面时会使用随机彩色纹理。")
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    color: AppTheme.textSecondary
                }
                PrimaryButton {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("新建图解")
                    onClicked: root.createRequested()
                }
            }
        }

        SoftCard {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.viewModel && root.viewModel.patternCount > 0 && root.libraryModel && root.libraryModel.count === 0

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(parent.width - 32, 280)
                spacing: 10

                Label {
                    Layout.fillWidth: true
                    text: qsTr("没有符合条件的图解")
                    horizontalAlignment: Text.AlignHCenter
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                    color: AppTheme.textPrimary
                }

                Label {
                    Layout.fillWidth: true
                    text: qsTr("试试其他关键词，或者切换图解状态。")
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    color: AppTheme.textSecondary
                }

                SoftButton {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("清除筛选")
                    onClicked: {
                        searchField.clear();
                        if (root.libraryModel) {
                            root.libraryModel.searchText = "";
                            root.libraryModel.filterIndex = 0;
                        }
                    }
                }
            }
        }

        GridView {
            id: grid
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.libraryModel && root.libraryModel.count > 0
            clip: true
            cellWidth: width >= 620 ? width / 3 : width / 2
            cellHeight: 226
            model: root.libraryModel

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
                    elevated: true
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
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.margins: 12
                        spacing: 4
                        Label {
                            Layout.fillWidth: true
                            text: card.name
                            elide: Text.ElideRight
                            font.pixelSize: 16
                            font.weight: Font.DemiBold
                            color: AppTheme.textPrimary
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            visible: card.yarnColors.length > 0 || card.yarnName.length > 0 || card.hookSize.length > 0
                            spacing: 4
                            Repeater {
                                model: card.yarnColors.slice(0, 3)
                                delegate: Rectangle {
                                    required property string modelData
                                    width: 12
                                    height: 12
                                    radius: 6
                                    color: modelData
                                    border.color: Qt.darker(color, 1.15)
                                }
                            }
                            Label {
                                Layout.fillWidth: true
                                text: [card.yarnName, card.hookSize].filter(v => v.length > 0).join(" · ")
                                elide: Text.ElideRight
                                color: AppTheme.textSecondary
                                font.pixelSize: 10
                            }
                        }
                        Label {
                            text: qsTr("修改于 %1").arg(Qt.formatDate(new Date(card.updatedAt), "MM-dd"))
                            color: AppTheme.primaryDark
                            font.pixelSize: 10
                        }
                    }
                    TapHandler {
                        onTapped: root.detailRequested(card.patternId, card.name, card.hookSize, card.yarnName, card.yarnColors, card.notes)
                    }
                }
            }
        }
    }
}
