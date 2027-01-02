import QtQuick

Item {
    id: overlay
    required property var viewer
    required property int pageIndex
    property var links: []
    property rect crop: Qt.rect(0, 0, 1, 1)
    property bool hasCrop: false
    readonly property string cropKey: [viewer.trim, viewer.turns, viewer.documentLayer].join("/")
    onCropKeyChanged: hasCrop = false
    clip: true
    Component.onCompleted: win.reader.requestLinks(pageIndex)
    Connections {
        target: win.reader
        function onLinksReady(serial, page, links) {
            if (overlay.viewer.book?.serial === serial && page === overlay.pageIndex)
                overlay.links = links;
        }
        function onCropReady(serial, page, turns, layer, rect) {
            const v = overlay.viewer;
            if (v.book?.serial === serial && page === overlay.pageIndex && v.turns === turns && v.documentLayer === layer && v.trim) {
                overlay.crop = rect;
                overlay.hasCrop = true;
                if (v.pendingHit?.page === page)
                    v.revealHit(v.pendingHit, rect);
            }
        }
    }

    function project(box) {
        return viewer.project(box, crop);
    }
    function linkAt(x, y) {
        // Invert the display transform once before testing annotation coordinates.
        if (viewer.trim) {
            x = crop.x + x * crop.width;
            y = crop.y + y * crop.height;
        }
        for (let i = 0; i < viewer.turns; ++i) {
            const prev = x;
            x = y;
            y = 1 - prev;
        }
        for (const link of links) {
            const dx = (x - link.x) / link.width, dy = (y - link.y) / link.height;
            if (dx < 0 || dy < 0 || dx > 1 || dy > 1)
                continue;
            if (link.shape === "oval" && Math.hypot(dx - .5, dy - .5) > .5)
                continue;
            if (link.shape === "poly") {
                let inside = false;
                let a = link.points[link.points.length - 1];
                for (const b of link.points) {
                    if ((a.y > y) !== (b.y > y) && x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x)
                        inside = !inside;
                    a = b;
                }
                if (!inside)
                    continue;
            }
            return link.target;
        }
        return -1;
    }
    function dismissPreview() {
        previewDelay.stop();
        previewDelay.page = -1;
        if (viewer.previewOverlay === overlay)
            viewer.previewOverlay = null;
    }
    HoverHandler {
        id: hover
        enabled: overlay.visible && overlay.links.length > 0 && !overlay.viewer.popupOpen && !overlay.viewer.loupe && !overlay.viewer.seeking
        readonly property int destination: enabled && hovered && overlay.width > 0 && overlay.height > 0 ? overlay.linkAt(point.position.x / overlay.width, point.position.y / overlay.height) : -1
        cursorShape: destination >= 0 ? Qt.PointingHandCursor : Qt.ArrowCursor
        readonly property bool canPreview: destination >= 0 && win.active && !win.menuActive && !win.reader.busy && !overlay.viewer.scrolling && !overlay.viewer.playing
        readonly property int previewTarget: canPreview ? destination : -1
        onPreviewTargetChanged: {
            overlay.dismissPreview();
            if (previewTarget >= 0) {
                overlay.viewer.previewOverlay = overlay;
                previewDelay.restart();
            }
        }
    }
    Timer {
        id: previewDelay
        property int page: -1
        interval: win.kit.tooltipDelay
        onTriggered: page = hover.previewTarget
    }
    Loader {
        // Keep the card outside the clipped sheet and load it only after the hover delay.
        parent: overlay.viewer
        z: 2
        active: overlay.viewer.previewOverlay === overlay && previewDelay.page >= 0
        sourceComponent: PagePreview {
            objectName: "linkPreview"
            viewer: overlay.viewer
            pageIndex: previewDelay.page
            anchorPoint: overlay.mapToItem(overlay.viewer, hover.point.position)
            link: true
        }
    }
    Repeater {
        model: overlay.viewer.pageHits[overlay.pageIndex] || []
        delegate: Rectangle {
            required property var modelData
            readonly property rect box: overlay.project(modelData.rect)
            x: box.x * overlay.width
            y: box.y * overlay.height
            width: box.width * overlay.width
            height: box.height * overlay.height
            color: modelData.indices.includes(overlay.viewer.activeHit) ? "#99ffa724" : "#62ffdb48"
            radius: 2
        }
    }
}
