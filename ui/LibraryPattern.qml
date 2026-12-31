import QtQuick

// A single transparent tile, anchored on the right so the cat stays visible.
Canvas {
    id: pattern
    objectName: "libraryPattern"
    property bool headerMode: false
    property bool verticalFade: false
    required property bool compact
    required property bool dragging
    required property bool night
    readonly property url tile: Qt.resolvedUrl("library-pattern.svg")
    // Supersample thin lines even on a standard-density screen.
    readonly property real density: 2
    width: parent.width * density
    height: parent.height * density
    transformOrigin: Item.TopLeft
    scale: 1 / density
    smooth: true
    antialiasing: true
    readonly property bool narrow: parent.width < 550
    readonly property color ink: night ? "#98f2d4" : "#006857"
    opacity: dragging ? (night ? .51 : .53) : (night ? .34 : .38)
    Behavior on opacity {
        NumberAnimation {
            duration: 180
        }
    }
    property bool loaded: false
    Component.onCompleted: {
        loadImage(tile);
        // A cached tile can be ready synchronously, without an imageLoaded signal.
        loaded = isImageLoaded(tile);
    }
    onImageLoaded: {
        loaded = isImageLoaded(tile);
        requestPaint();
    }
    onCanvasSizeChanged: requestPaint()
    onCompactChanged: requestPaint()
    onInkChanged: requestPaint()
    onPaint: {
        if (!isImageLoaded(tile))
            return;
        const c = getContext("2d");
        c.reset();
        const wBox = width / density, hBox = height / density;
        c.scale(density, density);
        c.roundedRect(0, 0, wBox, hBox, 20, 20);
        c.clip();
        const h = headerMode ? 115 : compact ? 148 : 184;
        const w = h * 520 / 184;
        const top = (hBox - h) / 2;
        for (let x = wBox - (headerMode ? 35 : 0) - w; x + w > 0; x -= w)
            for (let y = top > 0 ? top - h : top; y < hBox; y += h)
                c.drawImage(tile, x, y, w, h);
        let fade;
        if (headerMode) {
            fade = c.createLinearGradient(0, 0, wBox, 0);
            fade.addColorStop(.4, Qt.rgba(ink.r, ink.g, ink.b, 0));
            fade.addColorStop(.7, ink);
            fade.addColorStop(.86, ink);
            fade.addColorStop(1, Qt.rgba(ink.r, ink.g, ink.b, 0));
        } else if (verticalFade) {
            fade = c.createLinearGradient(0, 0, 0, hBox);
            fade.addColorStop(.2, ink);
            fade.addColorStop(1, Qt.rgba(ink.r, ink.g, ink.b, 0));
        } else {
            fade = c.createLinearGradient(narrow ? wBox * .31 : 0, 0, wBox, 0);
            fade.addColorStop(.28, Qt.rgba(ink.r, ink.g, ink.b, 0));
            fade.addColorStop(.40, Qt.rgba(ink.r, ink.g, ink.b, .067));
            fade.addColorStop(.57, Qt.rgba(ink.r, ink.g, ink.b, .69));
            fade.addColorStop(.79, ink);
        }
        c.globalCompositeOperation = "source-in";
        c.fillStyle = fade;
        c.fillRect(0, 0, wBox, hBox);
    }
}
