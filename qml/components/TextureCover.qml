import QtQuick

Rectangle {
    id: root

    property color tint: "#81986B"
    property int seed: 0
    property url imageSource

    radius: AppTheme.radiusMedium
    clip: true
    color: root.tint

    Image {
        anchors.fill: parent
        source: root.imageSource.toString().length > 0 ? root.imageSource : "../assets/gzapp/crochet-texture.png"
        fillMode: Image.PreserveAspectCrop
        opacity: root.imageSource.toString().length > 0 ? 1 : 0.28
        mipmap: true
        sourceSize.width: Math.max(160, width * 2)
        sourceSize.height: Math.max(120, height * 2)
    }

    Rectangle {
        anchors.fill: parent
        color: "transparent"
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.2)
        radius: root.radius
    }
}
