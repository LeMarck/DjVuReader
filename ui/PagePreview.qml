import QtQuick

Rectangle {
    id: card
    required property var viewer
    required property int pageIndex
    required property point anchorPoint
    required property bool link
    readonly property int margin: 12
    readonly property bool available: pageIndex >= 0 && pageIndex < viewer.count && !!viewer.book
    readonly property real above: anchorPoint.y - height - 22
    visible: available && width > 40 && height > 36
    width: Math.max(0, Math.min(link ? 344 : 152, viewer.width - 2 * margin))
    height: Math.max(0, Math.min(scan.status === Image.Error ? 44 : link ? 120 : 214, viewer.height - 2 * margin))
    x: Math.round(Math.max(margin, Math.min(anchorPoint.x - width / 2, viewer.width - width - margin)))
    y: Math.round(link && anchorPoint.y + 22 + height <= viewer.previewBottom - margin ? anchorPoint.y + 22 : Math.max(margin, above))
    radius: 10
    color: win.kit.paper
    border.color: win.kit.line

    Text {
        x: 12
        width: parent.width - 24
        height: 24
        y: scan.status === Image.Error ? 10 : card.link ? 6 : parent.height - 30
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: card.link ? Text.AlignLeft : Text.AlignHCenter
        text: card.available ? qsTranslate("Reader", "Страница %1").arg(card.viewer.pageLabel(card.pageIndex)) : ""
        elide: Text.ElideMiddle
        font.bold: true
        color: card.link ? win.kit.accent : win.kit.ink
    }
    Image {
        id: scan
        x: 10
        y: card.link ? 34 : 10
        width: parent.width - 20
        height: Math.max(0, parent.height - 44)
        asynchronous: true
        sourceSize.width: card.link ? 816 : 408
        source: card.available ? card.viewer.imageUrl(card.pageIndex, false) : ""
        fillMode: card.link ? Image.PreserveAspectCrop : Image.PreserveAspectFit
        verticalAlignment: card.link ? Image.AlignTop : Image.AlignVCenter
        clip: true
        visible: status === Image.Ready
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border.color: win.kit.line
            radius: 2
        }
    }
}
