import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: view
    objectName: "viewer"
    property var book
    property bool ready: false
    property real zoom: 1
    // Whole-page fitting may require less than the manual 50% minimum.
    property real fitRatio: 0
    property bool widthFit: false
    property int mode: 0
    readonly property int tone: win.night ? 1 : 0
    property int turns: 0
    property bool trim: false
    property int brightness: 0
    property int contrast: 0
    property int speed: 40
    property bool loupe: false
    property bool playing: false
    property int selected: 0
    readonly property bool full: win.visibility === Window.FullScreen
    property bool panelsHidden: false
    // Edge previews overlay the page without resizing it.
    property int previewEdge: 0
    readonly property bool popupOpen: panel.visible || toc.visible || info.visible || speedMenu.visible || win.updatePanelVisible
    property var previousZoom: null
    readonly property int count: book ? book.total : 0
    readonly property int columns: mode === 2 ? 2 : 1
    readonly property int first: selected - selected % columns
    readonly property int page: mode ? selected : locate(scroll.contentY)
    readonly property var offsets: {
        let a = [0];
        for (let i = 0; i < count; ++i)
            a.push(a[i] + ratio(i));
        return a;
    }
    function ratio(i) {
        let r = book.ratios[i];
        return turns % 2 ? 1 / r : r;
    }
    readonly property real available: Math.max(1, scroll.width - (width < 600 ? 12 : 48))
    readonly property real sheetWidth: widthFit ? fittedWidth : fitRatio > 0 ? Math.max(1, Math.min(available, (scroll.height - 12) / fitRatio)) : baseWidth * zoom
    readonly property real baseWidth: {
        let w = available;
        if (!mode || !count)
            return Math.min(1050, w);
        let r = ratio(first);
        if (columns === 2 && first + 1 < count)
            r = Math.max(r, ratio(first + 1));
        return Math.max(1, Math.min((w - 12 * (columns - 1)) / columns, (scroll.height - 12) / r));
    }
    readonly property real rowWidth: sheetWidth * (mode ? Math.min(columns, count - first) : 1) + (mode === 2 && first + 1 < count ? 12 : 0)
    readonly property real rowHeight: mode && count ? sheetWidth * Math.max(ratio(first), columns === 2 && first + 1 < count ? ratio(first + 1) : 0) : 0
    function imageUrl(index) {
        return "image://pages/" + [book.serial, index, turns, Number(trim), tone, brightness, contrast].join("/");
    }
    function pageTop(i) {
        return offsets[i] * sheetWidth + i * 12;
    }
    function locate(y, w = sheetWidth) {
        let lo = 0, hi = count;
        while (lo + 1 < hi) {
            let mid = (lo + hi) >> 1;
            if (offsets[mid] * w + mid * 12 <= y + .5)
                lo = mid;
            else
                hi = mid;
        }
        return lo;
    }
    function fraction() {
        if (mode)
            return scroll.contentY / Math.max(1, scroll.contentHeight - scroll.height);
        return Math.max(0, (scroll.contentY - pageTop(page)) / (pageTop(page + 1) - pageTop(page)));
    }
    function horizontal() {
        return scroll.contentX / Math.max(1, scroll.contentWidth - scroll.width);
    }
    function jump(i, f = 0, x = 0) {
        if (i < 0 || i >= count)
            return;
        previousZoom = null;
        scroll.cancelFlick();
        motion.elapsed = 0;
        selected = i;
        let limit = Math.max(0, scroll.contentHeight - scroll.height);
        scroll.contentY = mode ? f * limit : Math.min(limit, pageTop(i) + f * (pageTop(i + 1) - pageTop(i)));
        scroll.contentX = Math.max(0, scroll.contentWidth - scroll.width) * x;
        scroll.forceActiveFocus();
        if (ready)
            saveLater.restart();
    }
    function step(direction) {
        jump((mode ? first : page) + direction * columns);
    }
    function configure(layout, rotation, z) {
        let i = page, f = layout === mode ? fraction() : 0;
        let x = scroll.contentWidth > scroll.width ? horizontal() : .5;
        fitRatio = 0;
        widthFit = false;
        mode = layout;
        turns = (rotation + 4) % 4;
        zoom = Math.max(.5, Math.min(4, z));
        jump(i, f, x);
    }
    function bounded(value, max) {
        return Math.max(0, Math.min(value, max));
    }
    // Preserve the point under the cursor. Page gaps stay 12 px at any zoom.
    function scaleAt(z, x, y, byWidth = false) {
        scroll.cancelFlick();
        previousZoom = null;
        const i = mode ? first : locate(scroll.contentY + y);
        const oldTop = mode ? (scroll.contentHeight - rowHeight) / 2 : pageTop(i);
        const dy = (scroll.contentY + y - oldTop) / sheetWidth;
        const dx = (scroll.contentX + x - scroll.contentWidth / 2) / sheetWidth;
        fitRatio = 0;
        widthFit = byWidth;
        zoom = Math.max(.5, Math.min(4, z));
        const top = mode ? (scroll.contentHeight - rowHeight) / 2 : pageTop(i);
        scroll.contentY = bounded(top + dy * sheetWidth - y, scroll.contentHeight - scroll.height);
        scroll.contentX = bounded(scroll.contentWidth / 2 + dx * sheetWidth - x, scroll.contentWidth - scroll.width);
        saveLater.restart();
    }
    readonly property real effectiveZoom: fitRatio || widthFit ? sheetWidth / baseWidth : zoom
    function relativeZoom(z, x, y) {
        if ((effectiveZoom <= .5 && z <= effectiveZoom) || (effectiveZoom >= 4 && z >= effectiveZoom))
            return;
        scaleAt(z, x, y);
    }
    function adjust(multiplier) {
        relativeZoom(effectiveZoom * multiplier, scroll.width / 2, mode ? scroll.height / 2 : 0);
    }
    function magnify(z) {
        scaleAt(z, scroll.width / 2, mode ? scroll.height / 2 : 0);
    }
    readonly property real fittedWidth: {
        const sheets = Math.max(1, Math.min(columns, count - first));
        return Math.max(1, (available - 12 * (sheets - 1)) / sheets);
    }
    function fitWidth(x = scroll.width / 2, y = mode ? scroll.height / 2 : 0) {
        scaleAt(fittedWidth / baseWidth, x, y, true);
    }
    function fitPage() {
        const i = page;
        magnify(1);
        if (!mode)
            fitRatio = ratio(i);
        jump(i);
    }
    function smartAt(x, y) {
        if (!ready || popupOpen || loupe || y < 0 || y >= scroll.height)
            return;
        if (previousZoom) {
            const saved = previousZoom;
            widthFit = saved.widthFit;
            fitRatio = saved.fitRatio;
            zoom = saved.zoom;
            jump(saved.page, saved.fraction, saved.horizontal);
        } else {
            const saved = {
                widthFit: widthFit,
                fitRatio: fitRatio,
                zoom: zoom,
                page: page,
                fraction: fraction(),
                horizontal: horizontal()
            };
            fitWidth(x, y);
            previousZoom = saved;
        }
    }
    // Mouse clicks should leave navigation keys with the document.
    component ReadingButton: ActionButton {
        focusPolicy: Qt.TabFocus
    }
    function openInfo() {
        info.open();
    }
    function keyboardInBars() {
        if (number.activeFocus)
            return true;
        if (!win.activeFocusItem || !win.activeFocusItem.visualFocus)
            return false;
        for (let item = win.activeFocusItem; item; item = item.parent)
            if (item === header || item === footer)
                return true;
        return false;
    }
    function setPanelsHidden(hidden) {
        hidePreview.stop();
        previewEdge = 0;
        // In paged layouts the viewport height also sets the page scale.
        const preserve = ready && mode && panelsHidden !== hidden;
        const y = preserve ? fraction() : 0;
        const x = preserve ? horizontal() : 0;
        panelsHidden = hidden;
        if (preserve) {
            scroll.cancelFlick();
            scroll.contentY = y * Math.max(0, scroll.contentHeight - scroll.height);
            scroll.contentX = x * Math.max(0, scroll.contentWidth - scroll.width);
        }
        if (ready && !popupOpen)
            scroll.forceActiveFocus();
    }
    function preview(edge) {
        if (!panelsHidden || popupOpen || number.activeFocus)
            return;
        previewEdge = edge;
        hidePreview.restart();
    }
    function navigate() {
        if (book.outline.length)
            toc.open();
        else {
            number.forceActiveFocus();
            number.selectAll();
        }
    }
    Connections {
        target: win.reader
        function onSmartZoom(position) {
            const point = scroll.mapFromItem(null, position.x, position.y);
            view.smartAt(point.x, point.y);
        }
    }
    Shortcut {
        sequence: "F8"
        enabled: !view.popupOpen
        onActivated: view.setPanelsHidden(!view.panelsHidden)
    }
    Shortcut {
        sequence: "F6"
        enabled: !view.popupOpen
        onActivated: {
            view.setPanelsHidden(false);
            backButton.forceActiveFocus(Qt.TabFocusReason);
        }
    }
    Shortcut {
        sequence: "Ctrl+I"
        enabled: !view.popupOpen
        onActivated: view.openInfo()
    }
    Shortcut {
        sequences: ["Ctrl++", "Ctrl+="]
        enabled: !view.popupOpen
        onActivated: view.adjust(1.2)
    }
    Shortcut {
        sequence: "Ctrl+-"
        enabled: !view.popupOpen
        onActivated: view.adjust(1 / 1.2)
    }
    Shortcut {
        sequence: "Ctrl+0"
        enabled: !view.popupOpen
        onActivated: view.magnify(1)
    }
    Shortcut {
        sequence: "Ctrl+1"
        enabled: !view.popupOpen
        onActivated: view.fitWidth()
    }
    Shortcut {
        sequence: "Ctrl+2"
        enabled: !view.popupOpen
        onActivated: view.fitPage()
    }
    function goBack() {
        if (info.visible)
            info.close();
        else if (speedMenu.visible)
            speedMenu.close();
        else if (panel.visible)
            panel.close();
        else if (toc.visible)
            toc.close();
        else if (loupe)
            loupe = false;
        else if (playing)
            playing = false;
        else if (panelsHidden)
            setPanelsHidden(false);
        else if (full)
            win.toggleFull();
        else
            win.leave();
    }
    function persist() {
        if (!ready)
            return;
        win.reader.save(page, fraction(), zoom, horizontal());
        win.reader.saveDisplay({
            mode,
            turns,
            trim,
            brightness,
            contrast,
            speed,
            fitRatio,
            widthFit
        });
    }
    Component.onCompleted: {
        book = win.reader.book;
        let d = book.display;
        mode = d.mode || 0;
        turns = d.turns || 0;
        trim = !!d.trim;
        brightness = d.brightness || 0;
        contrast = d.contrast || 0;
        speed = d.speed || 40;
        widthFit = !!d.widthFit;
        fitRatio = d.fitRatio || 0;
        zoom = book.zoom;
        Qt.callLater(restore);
    }
    function restore() {
        jump(book.page, book.fraction, book.horizontal);
        ready = true;
    }
    onFullChanged: setPanelsHidden(full)
    Timer {
        id: hidePreview
        interval: 1500
        onTriggered: {
            if (view.popupOpen || headerHover.hovered || footerHover.hovered || view.keyboardInBars())
                restart();
            else
                view.previewEdge = 0;
        }
    }
    HoverHandler {
        enabled: view.panelsHidden
        onPointChanged: {
            if (point.position.y < 10)
                view.preview(Qt.TopEdge);
            else if (point.position.y > view.height - 10)
                view.preview(Qt.BottomEdge);
        }
    }
    BookInfo {
        id: info
        viewer: view
        onClosed: scroll.forceActiveFocus()
    }
    // Flickable can clamp contentY before reporting the new contentHeight.
    // Keep the last offset measured at the previous width until layout settles.
    property real previousWidth: 0
    property real previousY: 0
    onReadyChanged: if (ready) {
        previousWidth = sheetWidth;
        previousY = scroll.contentY;
    }
    function syncWidth() {
        if (previousWidth === sheetWidth)
            return;
        const before = previousWidth;
        previousWidth = sheetWidth;
        if (ready && !mode && before > 0) {
            const i = locate(previousY, before);
            const f = (previousY - offsets[i] * before - i * 12) / (ratio(i) * before + 12);
            scroll.contentY = Math.max(0, pageTop(i) + f * (ratio(i) * sheetWidth + 12));
            previousY = scroll.contentY;
        }
    }
    onPlayingChanged: if (!playing)
        saveLater.restart()
    Timer {
        id: saveLater
        interval: 180
        onTriggered: view.persist()
    }
    Timer {
        interval: 1000
        repeat: true
        running: view.playing
        onTriggered: view.persist()
    }
    Timer {
        id: motion
        interval: 16
        repeat: true
        running: view.playing && !view.popupOpen && !scroll.moving && Application.state === Qt.ApplicationActive
        property real elapsed: 0
        onRunningChanged: elapsed = 0
        onTriggered: view.advance(interval)
        objectName: "autoScrollTimer"
    }
    function advance(ms) {
        let limit = mode ? scroll.contentHeight - scroll.height : Math.max(0, pageTop(count) - scroll.height);
        if (scroll.contentY < limit - .01) {
            scroll.contentY = Math.min(limit, scroll.contentY + speed * ms / 1000);
        } else if (mode && first + columns < count) {
            motion.elapsed += ms;
            if (motion.elapsed >= scroll.height * 1000 / speed) {
                motion.elapsed = 0;
                step(1);
            }
        } else
            playing = false;
    }
    ReadingPanel {
        id: panel
        viewer: view
        onClosed: {
            view.persist();
            scroll.forceActiveFocus();
        }
    }
    Rectangle {
        anchors.fill: parent
        color: "#141619"
        visible: win.night
    }
    Rectangle {
        id: header
        objectName: "readingHeader"
        z: 3
        MouseArea {
            anchors.fill: parent
        }
        HoverHandler {
            id: headerHover
        }
        visible: !view.panelsHidden || view.previewEdge === Qt.TopEdge
        width: parent.width
        height: visible ? 56 : 0
        color: win.paper
        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 5
            ActionButton {
                id: backButton
                glyph: "back"
                hint: "К библиотеке"
                onClicked: win.leave()
            }
            Item {
                Layout.fillWidth: true
                Layout.minimumWidth: infoButton.width
                Layout.preferredHeight: infoButton.height
                Text {
                    id: fileName
                    objectName: "fileName"
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.max(0, Math.min(implicitWidth, parent.width - infoButton.width - 2))
                    text: view.book ? view.book.title : ""
                    textFormat: Text.PlainText
                    elide: Text.ElideMiddle
                    color: win.ink
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                }
                ActionButton {
                    id: infoButton
                    objectName: "infoButton"
                    anchors.left: fileName.right
                    anchors.leftMargin: 2
                    glyph: "info"
                    hint: "Свойства документа"
                    ink: hovered || visualFocus ? win.green : win.muted
                    onClicked: view.openInfo()
                }
            }
            ReadingButton {
                objectName: "lensButton"
                glyph: "loupe"
                hint: view.loupe ? "Закрыть лупу" : "Лупа ×2"
                selected: view.loupe
                onClicked: {
                    view.playing = false;
                    view.loupe = !view.loupe;
                }
            }
            Row {
                ReadingButton {
                    objectName: "playButton"
                    glyph: view.playing ? "pause" : "play"
                    hint: view.playing ? "Пауза" : "Автопрокрутка"
                    selected: view.playing
                    onClicked: {
                        view.loupe = false;
                        view.playing = !view.playing;
                    }
                }
                ActionButton {
                    objectName: "speedButton"
                    glyph: "speed"
                    hint: "Скорость прокрутки"
                    implicitWidth: 24
                    onClicked: speedMenu.open()
                    Popup {
                        id: speedMenu
                        x: -110
                        y: parent.height + 6
                        padding: 14
                        background: Rectangle {
                            radius: 12
                            color: win.paper
                            border.color: win.line
                        }
                        Column {
                            spacing: 8
                            Text {
                                text: "Скорость · " + view.speed + " пкс/с"
                                color: win.ink
                                font.pixelSize: 14
                            }
                            Slider {
                                objectName: "speedSlider"
                                Accessible.name: "Скорость прокрутки"
                                from: 10
                                to: 160
                                stepSize: 1
                                value: view.speed
                                onMoved: {
                                    view.speed = Math.round(value);
                                    saveLater.restart();
                                }
                            }
                        }
                    }
                }
            }
            Rectangle {
                Layout.preferredWidth: 1
                Layout.preferredHeight: 20
                color: win.line
                Layout.leftMargin: 5
                Layout.rightMargin: 5
            }
            ReadingButton {
                glyph: "minus"
                enabled: view.effectiveZoom > .5
                hint: "Уменьшить"
                onClicked: view.adjust(1 / 1.2)
            }
            ReadingButton {
                text: view.fitRatio ? "Лист" : Math.round(view.effectiveZoom * 100) + "%"
                hint: view.mode ? "Вписать страницу" : "По ширине"
                onClicked: view.mode ? view.magnify(1) : view.fitWidth()
            }
            ReadingButton {
                objectName: "zoomInButton"
                glyph: "plus"
                enabled: view.effectiveZoom < 4
                hint: "Увеличить"
                onClicked: view.adjust(1.2)
            }
            ActionButton {
                objectName: "fullscreen"
                glyph: "full"
                hint: (view.full ? "Выйти из полного экрана" : "Полный экран") + (Qt.platform.os === "osx" ? " · ⌃⌘F" : " · F11")
                onClicked: win.toggleFull()
            }
            ActionButton {
                objectName: "display"
                glyph: "switches"
                hint: "Настройки чтения"
                onClicked: panel.open()
            }
        }
    }
    Flickable {
        id: scroll
        objectName: "scroll"
        anchors {
            top: view.panelsHidden ? parent.top : header.bottom
            bottom: view.panelsHidden ? parent.bottom : footer.top
            left: parent.left
            right: parent.right
        }
        clip: true
        contentWidth: Math.max(width, view.rowWidth)
        contentHeight: view.mode ? Math.max(height, view.rowHeight) : view.count && view.offsets.length > view.count ? Math.max(view.pageTop(view.count), view.pageTop(view.count - 1) + height) : 0
        onContentHeightChanged: view.syncWidth()
        boundsBehavior: Flickable.StopAtBounds
        onContentYChanged: {
            if (view.previousWidth === view.sheetWidth)
                view.previousY = contentY;
            if (view.ready && !view.playing)
                saveLater.restart();
        }
        onContentXChanged: if (view.ready)
            saveLater.restart()
        ScrollBar.vertical: ScrollBar {}
        ScrollBar.horizontal: ScrollBar {}
        Keys.onPressed: event => {
            let step = height * .9;
            let key = event.key;
            if (key === Qt.Key_Left || key === Qt.Key_Right || (view.mode && [Qt.Key_PageUp, Qt.Key_PageDown, Qt.Key_Space].includes(key))) {
                view.step(key === Qt.Key_Left || key === Qt.Key_PageUp ? -1 : 1);
                event.accepted = true;
                return;
            }
            switch (key) {
            case Qt.Key_Down:
                step = 50;
                break;
            case Qt.Key_Up:
                step = -50;
                break;
            case Qt.Key_PageUp:
                step = -step;
                break;
            case Qt.Key_PageDown:
            case Qt.Key_Space:
                break;
            case Qt.Key_Home:
                view.jump(0);
                return;
            case Qt.Key_End:
                view.jump(view.count - 1);
                return;
            default:
                return;
            }
            contentY = Math.max(0, Math.min(contentHeight - height, contentY + step));
            event.accepted = true;
        }
        WheelHandler {
            acceptedModifiers: Qt.ControlModifier
            target: null
            onWheel: event => {
                let p = scroll.mapFromItem(null, point.scenePosition.x, point.scenePosition.y);
                view.relativeZoom(view.effectiveZoom * (event.angleDelta.y > 0 ? 1.12 : 1 / 1.12), p.x, p.y);
            }
        }
        PinchHandler {
            target: null
            property real starting: 1
            onActiveChanged: if (active)
                starting = view.effectiveZoom
            onActiveScaleChanged: if (active) {
                let p = scroll.mapFromItem(null, centroid.scenePosition.x, centroid.scenePosition.y);
                view.relativeZoom(starting * activeScale, p.x, p.y);
            }
        }
        TapHandler {
            enabled: !view.loupe
            exclusiveSignals: TapHandler.SingleTap | TapHandler.DoubleTap
            onSingleTapped: if (!view.popupOpen)
                view.setPanelsHidden(!view.panelsHidden)
            onDoubleTapped: point => {
                let p = scroll.mapFromItem(null, point.scenePosition.x, point.scenePosition.y);
                view.smartAt(p.x, p.y);
            }
        }
        DragHandler {
            target: null
            enabled: view.mode !== 0 && view.effectiveZoom <= 1 && !view.loupe
            yAxis.enabled: false
            onActiveChanged: if (!active && Math.abs(translation.x) > 45)
                view.step(translation.x < 0 ? 1 : -1)
        }
        Repeater {
            model: view.count
            delegate: Loader {
                id: sheet
                required property int index
                x: (scroll.contentWidth - view.rowWidth) / 2 + (view.mode ? (index - view.first) * (width + 12) : 0)
                y: view.mode ? (scroll.contentHeight - height) / 2 : view.pageTop(index)
                width: view.sheetWidth
                height: view.ratio(index) * width
                active: view.mode ? index >= view.first && index < view.first + view.columns : y + height >= scroll.contentY - 400 && y < scroll.contentY + scroll.height + 400
                sourceComponent: Rectangle {
                    color: view.tone === 1 ? "#202225" : "white"
                    Image {
                        id: scan
                        anchors.fill: parent
                        cache: false
                        asynchronous: true
                        sourceSize.width: Math.min(4096, Math.ceil(width * (view.loupe ? 2 : 1) * Screen.devicePixelRatio / 128) * 128)
                        source: view.imageUrl(sheet.index)
                    }
                    Text {
                        anchors.centerIn: parent
                        color: "#59716c"
                        visible: scan.status !== Image.Ready
                        text: scan.status === Image.Error ? "Ошибка страницы" : String(sheet.index + 1)
                    }
                }
            }
        }
    }
    Item {
        anchors.fill: scroll
        visible: view.loupe
        clip: true
        MouseArea {
            id: pointer
            enabled: view.loupe
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.CrossCursor
        }
        Rectangle {
            visible: pointer.containsMouse || pointer.pressed
            width: Math.min(290, parent.width - 8)
            height: Math.min(170, parent.height - 8)
            x: Math.max(0, Math.min(parent.width - width, pointer.mouseX - width / 2))
            y: Math.max(0, Math.min(parent.height - height, pointer.mouseY - height / 2))
            color: win.green
            radius: 5
            ShaderEffectSource {
                anchors.fill: parent
                anchors.margins: 3
                sourceItem: scroll
                sourceRect: Qt.rect(pointer.mouseX - width / 4, pointer.mouseY - height / 4, width / 2, height / 2)
            }
        }
    }
    ActionButton {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.topMargin: header.height + 10
        anchors.rightMargin: 10
        visible: view.loupe
        primary: true
        text: "Закрыть лупу"
        onClicked: {
            view.loupe = false;
            view.playing = false;
        }
    }
    Rectangle {
        objectName: "readingProgress"
        visible: view.count > 1 && !footer.visible
        anchors.bottom: parent.bottom
        width: parent.width * (view.page + 1) / Math.max(1, view.count)
        height: 2
        color: win.green
        opacity: 0.8
    }
    Rectangle {
        id: footer
        objectName: "readingFooter"
        z: 3
        MouseArea {
            anchors.fill: parent
        }
        HoverHandler {
            id: footerHover
        }
        visible: !view.panelsHidden || view.previewEdge === Qt.BottomEdge
        anchors.bottom: parent.bottom
        width: parent.width
        height: visible ? 50 : 0
        color: win.paper
        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 8
            ActionButton {
                objectName: "contents"
                glyph: "toc"
                hint: "Навигация"
                onClicked: view.navigate()
            }
            ActionButton {
                visible: view.mode !== 0
                glyph: "previous"
                hint: "Назад"
                enabled: view.first > 0
                onClicked: view.step(-1)
            }
            TextField {
                id: number
                objectName: "pageNumber"
                Accessible.name: "Номер страницы"
                Layout.preferredWidth: 52
                Layout.preferredHeight: 30
                horizontalAlignment: TextInput.AlignHCenter
                color: win.ink
                font.pixelSize: 14
                background: Rectangle {
                    radius: 7
                    color: win.soft
                    border.color: number.activeFocus ? win.green : "transparent"
                }
                validator: IntValidator {
                    bottom: 1
                    top: view.count
                }
                inputMethodHints: Qt.ImhDigitsOnly
                onAccepted: view.jump(Number(text) - 1)
                onActiveFocusChanged: if (activeFocus)
                    selectAll()
                Binding on text {
                    when: !number.activeFocus
                    value: String(view.page + 1)
                    restoreMode: Binding.RestoreNone
                }
            }
            Text {
                text: "/ " + view.count
                color: win.muted
            }
            Slider {
                id: progress
                Layout.fillWidth: true
                Layout.minimumWidth: 40
                from: 0
                to: Math.max(1, view.count - 1)
                stepSize: 1
                value: view.page
                enabled: view.count > 1
                onMoved: view.jump(Math.round(value))
                background: Rectangle {
                    x: progress.leftPadding
                    y: (progress.height - height) / 2
                    width: progress.availableWidth
                    height: 4
                    radius: 2
                    color: win.line
                    Rectangle {
                        width: parent.width * progress.visualPosition
                        height: 4
                        color: win.green
                        radius: 2
                    }
                }
                handle: Rectangle {
                    x: progress.leftPadding + progress.visualPosition * (progress.availableWidth - width)
                    y: (progress.height - height) / 2
                    width: 12
                    height: 12
                    radius: 6
                    color: win.green
                }
            }
            ActionButton {
                visible: view.mode !== 0
                glyph: "next"
                hint: "Вперёд"
                enabled: view.first + view.columns < view.count
                onClicked: view.step(1)
            }
            Text {
                visible: !view.mode || view.width > 400
                text: Math.round((view.page + 1) * 100 / Math.max(1, view.count)) + "%"
                color: win.green
                font.bold: true
            }
        }
    }
    Drawer {
        id: toc
        interactive: !!view.book && view.book.outline.length > 0
        objectName: "drawer"
        width: Math.min(view.width * .9, 390)
        height: view.height
        background: Rectangle {
            color: win.paper
        }
        ListView {
            anchors.fill: parent
            clip: true
            model: view.book ? view.book.outline : []
            header: Label {
                text: "Содержание"
                padding: 18
                font.bold: true
                font.pixelSize: 21
                color: win.ink
            }
            delegate: ItemDelegate {
                id: chapter
                required property var modelData
                width: ListView.view.width
                leftPadding: 16 + Math.min(5, modelData.depth) * 14
                contentItem: RowLayout {
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: chapter.modelData.title
                        textFormat: Text.PlainText
                        font.pixelSize: 15
                        color: win.ink
                    }
                    Text {
                        text: chapter.modelData.page + 1
                        color: win.green
                    }
                }
                background: Rectangle {
                    color: chapter.hovered || chapter.modelData.page === view.page ? win.tint : win.paper
                }
                onClicked: {
                    view.jump(modelData.page);
                    toc.close();
                }
            }
        }
    }
}
