pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property url source
    property real cropX: 0
    property real cropY: 0
    property real cropWidth: 1
    property real cropHeight: 1
    readonly property real minimumCropSize: 0.08
    readonly property real imageLeft: preview.x + (preview.width - preview.paintedWidth) / 2
    readonly property real imageTop: preview.y + (preview.height - preview.paintedHeight) / 2
    readonly property real imageWidth: preview.paintedWidth
    readonly property real imageHeight: preview.paintedHeight

    function resetCrop() {
        cropX = 0
        cropY = 0
        cropWidth = 1
        cropHeight = 1
    }

    function pointInRoot(area, mouse) {
        return area.mapToItem(root, mouse.x, mouse.y)
    }

    function beginInteraction(area, mouse) {
        const point = pointInRoot(area, mouse)
        area.startPointerX = point.x
        area.startPointerY = point.y
        area.startCropX = cropX
        area.startCropY = cropY
        area.startCropWidth = cropWidth
        area.startCropHeight = cropHeight
    }

    function moveCrop(area, mouse) {
        if (imageWidth <= 0 || imageHeight <= 0)
            return
        const point = pointInRoot(area, mouse)
        const dx = (point.x - area.startPointerX) / imageWidth
        const dy = (point.y - area.startPointerY) / imageHeight
        cropX = Math.max(0, Math.min(1 - cropWidth, area.startCropX + dx))
        cropY = Math.max(0, Math.min(1 - cropHeight, area.startCropY + dy))
    }

    function resizeCrop(area, mouse, horizontalDirection, verticalDirection) {
        if (imageWidth <= 0 || imageHeight <= 0)
            return
        const point = pointInRoot(area, mouse)
        const dx = (point.x - area.startPointerX) / imageWidth
        const dy = (point.y - area.startPointerY) / imageHeight
        let left = area.startCropX
        let top = area.startCropY
        let right = left + area.startCropWidth
        let bottom = top + area.startCropHeight

        if (horizontalDirection < 0)
            left = Math.max(0, Math.min(right - minimumCropSize, left + dx))
        else
            right = Math.min(1, Math.max(left + minimumCropSize, right + dx))
        if (verticalDirection < 0)
            top = Math.max(0, Math.min(bottom - minimumCropSize, top + dy))
        else
            bottom = Math.min(1, Math.max(top + minimumCropSize, bottom + dy))

        cropX = left
        cropY = top
        cropWidth = right - left
        cropHeight = bottom - top
    }

    Image {
        id: preview
        anchors.fill: parent
        source: root.source
        fillMode: Image.PreserveAspectFit
        asynchronous: true
    }

    Item {
        id: cropLayer
        x: root.imageLeft
        y: root.imageTop
        width: root.imageWidth
        height: root.imageHeight
        visible: width > 0 && height > 0

        Rectangle {
            x: 0
            y: 0
            width: parent.width
            height: frame.y
            color: "#88000000"
        }
        Rectangle {
            x: 0
            y: frame.y
            width: frame.x
            height: frame.height
            color: "#88000000"
        }
        Rectangle {
            x: frame.x + frame.width
            y: frame.y
            width: parent.width - x
            height: frame.height
            color: "#88000000"
        }
        Rectangle {
            x: 0
            y: frame.y + frame.height
            width: parent.width
            height: parent.height - y
            color: "#88000000"
        }

        Rectangle {
            id: frame
            x: root.cropX * cropLayer.width
            y: root.cropY * cropLayer.height
            width: root.cropWidth * cropLayer.width
            height: root.cropHeight * cropLayer.height
            color: "transparent"
            border.color: "white"
            border.width: 2

            MouseArea {
                id: moveArea
                anchors.fill: parent
                cursorShape: Qt.SizeAllCursor
                property real startPointerX
                property real startPointerY
                property real startCropX
                property real startCropY
                property real startCropWidth
                property real startCropHeight
                onPressed: mouse => root.beginInteraction(moveArea, mouse)
                onPositionChanged: mouse => {
                    if (pressed)
                        root.moveCrop(moveArea, mouse)
                }
            }

            Repeater {
                model: [
                    { horizontal: -1, vertical: -1, left: true, top: true },
                    { horizontal: 1, vertical: -1, left: false, top: true },
                    { horizontal: -1, vertical: 1, left: true, top: false },
                    { horizontal: 1, vertical: 1, left: false, top: false }
                ]

                Rectangle {
                    required property var modelData
                    width: 24
                    height: 24
                    radius: 12
                    color: AppTheme.primary
                    border.color: "white"
                    border.width: 2
                    x: modelData.left ? -width / 2 : frame.width - width / 2
                    y: modelData.top ? -height / 2 : frame.height - height / 2

                    MouseArea {
                        id: resizeArea
                        anchors.fill: parent
                        cursorShape: parent.modelData.horizontal === parent.modelData.vertical
                                     ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor
                        property real startPointerX
                        property real startPointerY
                        property real startCropX
                        property real startCropY
                        property real startCropWidth
                        property real startCropHeight
                        onPressed: mouse => {
                            root.beginInteraction(resizeArea, mouse)
                            mouse.accepted = true
                        }
                        onPositionChanged: mouse => {
                            if (pressed)
                                root.resizeCrop(resizeArea, mouse,
                                                parent.modelData.horizontal,
                                                parent.modelData.vertical)
                        }
                    }
                }
            }
        }
    }
}
