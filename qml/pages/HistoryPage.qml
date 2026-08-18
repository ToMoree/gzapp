pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root
    property string patternName
    property var viewModel
    signal backRequested
    signal startRequested
    background: Rectangle { color: AppTheme.canvas }

    function durationText(ms) {
        const minutes = Math.floor(ms / 60000)
        const hours = Math.floor(minutes / 60)
        const remain = minutes % 60
        return hours > 0 ? qsTr("%1 小时 %2 分").arg(hours).arg(remain) : qsTr("%1 分钟").arg(Math.max(1, minutes))
    }

    header: ToolBar {
        implicitHeight: 58
        background: Rectangle { color: AppTheme.canvas; border.color: AppTheme.outline }
        RowLayout {
            anchors.fill: parent
            Button { implicitWidth: 48; implicitHeight: 48; icon.source: "../assets/icons/back.svg"; Accessible.name: qsTr("返回图解详情"); flat: true; onClicked: root.backRequested() }
            Label { Layout.fillWidth: true; text: qsTr("制作历史"); horizontalAlignment: Text.AlignHCenter; font.weight: Font.DemiBold; color: AppTheme.textPrimary }
            Item { Layout.preferredWidth: 48 }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 16
        SoftCard {
            Layout.fillWidth: true
            Layout.preferredHeight: 104
            RowLayout {
                anchors.fill: parent
                TextureCover { Layout.preferredWidth: 82; Layout.fillHeight: true; tint: "#BD7D78" }
                ColumnLayout {
                    Layout.fillWidth: true
                    Label { text: root.patternName; font.pixelSize: 18; font.weight: Font.DemiBold; color: AppTheme.textPrimary }
                    Label { text: qsTr("完成记录只保存日期与总用时"); color: AppTheme.textSecondary; font.pixelSize: 11 }
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !root.viewModel || root.viewModel.count === 0
            spacing: 10
            Item { Layout.fillHeight: true }
            Image { Layout.alignment: Qt.AlignHCenter; source: "../assets/icons/clock.svg"; sourceSize.width: 52; sourceSize.height: 52 }
            Label { Layout.fillWidth: true; text: qsTr("还没有完成记录"); horizontalAlignment: Text.AlignHCenter; font.pixelSize: 20; font.weight: Font.DemiBold; color: AppTheme.textPrimary }
            Label { Layout.fillWidth: true; text: qsTr("完成一次制作后，这里会保存日期和用时摘要。"); horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; color: AppTheme.textSecondary }
            PrimaryButton { Layout.alignment: Qt.AlignHCenter; text: qsTr("返回图解详情"); onClicked: root.backRequested() }
            Item { Layout.fillHeight: true }
        }
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.viewModel && root.viewModel.count > 0
            model: root.viewModel ? root.viewModel.summaries : null
            spacing: 10
            clip: true
            delegate: SoftCard {
                id: historyCard
                required property int index
                required property double completedAt
                required property double totalElapsedMs
                width: ListView.view.width
                implicitHeight: 82
                RowLayout {
                    anchors.fill: parent
                    Rectangle { Layout.preferredWidth: 42; Layout.preferredHeight: 42; radius: 21; color: AppTheme.surfaceAccent; Label { anchors.centerIn: parent; text: historyCard.index + 1; color: AppTheme.primaryDark; font.weight: Font.DemiBold } }
                    ColumnLayout { Layout.fillWidth: true; Label { text: Qt.formatDateTime(new Date(historyCard.completedAt), "yyyy-MM-dd  hh:mm"); color: AppTheme.textPrimary; font.weight: Font.DemiBold } Label { text: qsTr("总用时 %1").arg(root.durationText(historyCard.totalElapsedMs)); color: AppTheme.textSecondary; font.pixelSize: 11 } }
                    Image { source: "../assets/icons/check.svg"; sourceSize.width: 24; sourceSize.height: 24 }
                }
            }
        }
    }
}
