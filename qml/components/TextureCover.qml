import QtQuick
import QtQuick.Effects

Item {
    id: root

    property color tint: "#81986B"
    property int seed: 0
    property url imageSource
    property real radius: AppTheme.radiusMedium

    Item {
        id: coverSource
        anchors.fill: parent
        layer.enabled: true
        visible: false

        Rectangle {
            anchors.fill: parent
            color: root.tint
        }

        Image {
            anchors.fill: parent
            source: root.imageSource.toString().length > 0 ? root.imageSource : "../assets/gzapp/crochet-texture.png"
            fillMode: Image.PreserveAspectCrop
            opacity: root.imageSource.toString().length > 0 ? 1 : 0.28
            mipmap: true
            sourceSize.width: Math.max(160, width * 2)
            sourceSize.height: Math.max(120, height * 2)
        }
    }

    Rectangle {
        id: roundedMask
        anchors.fill: parent
        radius: root.radius
        color: "white"
        layer.enabled: true
        visible: false
    }

    MultiEffect {
        anchors.fill: parent
        source: coverSource
        maskEnabled: true
        maskSource: roundedMask
    }

    Rectangle {
        anchors.fill: parent
        color: "transparent"
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.2)
        radius: root.radius
    }
}
