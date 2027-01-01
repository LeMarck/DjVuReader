import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: thumbnails
    required property var panel
    readonly property var viewer: panel.viewer
    readonly property bool active: visible && panel.visible
    Layout.fillWidth: true
    Layout.fillHeight: true
    Layout.leftMargin: 16
    Layout.rightMargin: 16
    spacing: 0

    GridView {
        id: grid
        objectName: "thumbnails"
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        readonly property int columns: win.reader.thumbnailColumns
        cellWidth: Math.max(1, Math.floor(width / columns))
        readonly property int previewWidth: Math.max(1, Math.min(246, cellWidth - 20))
        cellHeight: Math.min(Math.max(80, height), Math.ceil(previewWidth * 1.42) + 56)
        model: thumbnails.active ? thumbnails.viewer.count : 0
        currentIndex: -1
        readonly property int page: thumbnails.viewer.page
        function keepVisible() {
            forceLayout();
            if (page >= 0 && page < count)
                positionViewAtIndex(page, GridView.Contain);
        }
        onCountChanged: Qt.callLater(keepVisible)
        onPageChanged: Qt.callLater(keepVisible)
        onCellWidthChanged: Qt.callLater(keepVisible)
        onCellHeightChanged: Qt.callLater(keepVisible)
        onContentHeightChanged: Qt.callLater(keepVisible)
        onHeightChanged: Qt.callLater(keepVisible)
        ScrollBar.vertical: ScrollBar {}
        delegate: ItemDelegate {
            id: thumb
            required property int index
            objectName: "thumbnail" + index
            readonly property bool current: index === grid.page
            width: grid.cellWidth
            height: grid.cellHeight
            padding: 10
            hoverEnabled: true
            Accessible.name: qsTranslate("Reader", "Страница %1").arg(label.text)
            background: Rectangle {
                anchors.fill: parent
                anchors.margins: 4
                radius: 9
                color: thumb.current ? win.kit.tint : thumb.hovered ? win.kit.soft : "transparent"
                border.color: thumb.visualFocus ? win.kit.accent : "transparent"
            }
            contentItem: ColumnLayout {
                spacing: 8
                Image {
                    id: preview
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: grid.previewWidth
                    Layout.fillHeight: true
                    Layout.minimumHeight: 0
                    Layout.minimumWidth: 0
                    asynchronous: true
                    // Reuse decoded previews when the column count changes.
                    sourceSize.width: 408
                    source: thumbnails.active && index >= 0 ? thumbnails.viewer.imageUrl(index, false) : ""
                    fillMode: Image.PreserveAspectFit
                    Rectangle {
                        objectName: "thumbnailFrame" + thumb.index
                        anchors.centerIn: parent
                        width: preview.paintedWidth + 6
                        height: preview.paintedHeight + 6
                        visible: preview.status === Image.Ready
                        radius: 2
                        color: "transparent"
                        border.width: thumb.current ? 2 : 1
                        border.color: thumb.current ? win.kit.accent : win.kit.line
                    }
                }
                Text {
                    id: label
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: thumbnails.viewer.pageLabel(thumb.index)
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.pixelSize: 13
                    font.bold: thumb.current
                    color: thumb.current ? win.kit.accent : win.kit.muted
                }
            }
            onClicked: {
                thumbnails.viewer.visit(index);
                thumbnails.panel.finishVisit();
            }
        }
    }
    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: 1
        color: win.kit.line
    }
    RowLayout {
        Layout.preferredHeight: 54
        spacing: 16
        Text {
            id: caption
            Layout.fillWidth: true
            text: qsTranslate("Reader", "Страниц в ряду")
            color: win.kit.muted
            font.pixelSize: 13
        }
        SegmentedControl {
            objectName: "thumbnailColumns"
            Layout.minimumWidth: 132
            Layout.maximumWidth: 154
            Accessible.role: Accessible.Grouping
            Accessible.name: caption.text
            labels: ["1", "2", "3"]
            current: grid.columns - 1
            onChosen: choice => win.reader.thumbnailColumns = choice + 1
        }
    }
}
