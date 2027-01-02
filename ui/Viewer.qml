import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: view
    objectName: "viewer"
    property var book
    property bool ready: false
    property real zoom: 1
    // A one-time fit can fall outside the manual 50–400% range.
    property real fittedZoom: 0
    property string fitKind: ""
    property int mode: 0
    property int pageTheme: 0
    property bool separateCover: true
    readonly property int tone: pageTheme === 0 ? Number(win.night) : pageTheme - 1
    property int turns: 0
    property bool trim: false
    property int brightness: 0
    property int contrast: 0
    property int documentLayer: 0
    property int gamma: 100
    property int temperature: 0
    property var missingLayers: ({})
    readonly property bool layerMissing: !!missingLayers[page + "/" + documentLayer]
    property int speed: 40
    property bool loupe: false
    property bool playing: false
    property var previewOverlay: null
    readonly property bool scrolling: scroll.moving
    readonly property real previewBottom: footer.y
    readonly property bool seeking: seeker.pressed && seeker.previewing
    property int selected: 0
    readonly property bool full: win.visibility === Window.FullScreen
    property bool panelsHidden: false
    // Edge previews overlay the page without resizing it.
    property int previewEdge: 0
    readonly property bool navigationOpen: toc.visible
    readonly property real navigationCover: navigationOpen && toc.keepOpenAfterVisit ? toc.width : 0
    readonly property bool popupOpen: otherPopupOpen || navigationOpen
    readonly property bool otherPopupOpen: panel.visible || info.visible || tabs.menuVisible || speedMenu.visible || themeButton.menuVisible || win.blocked
    property var previousZoom: null
    readonly property int count: book ? book.total : 0
    readonly property int spreadOffset: mode === 2 && separateCover ? 1 : 0
    readonly property int first: mode === 2 && selected >= spreadOffset ? selected - (selected - spreadOffset) % 2 : selected
    readonly property int columns: mode === 2 && first >= spreadOffset && first + 1 < count ? 2 : 1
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
    readonly property real available: Math.max(1, scroll.width - Math.max(12, Math.min(48, scroll.width - 552)))
    readonly property real rowRatio: mode && count ? Math.max(ratio(first), columns === 2 ? ratio(first + 1) : 0) : 0
    // Reserve both bars even when hidden so auto-hide cannot change the page scale.
    readonly property real pageHeight: Math.max(1, height - header.implicitHeight - footer.implicitHeight - 12)
    readonly property real referenceWidth: Math.min(912, fittedWidth)
    readonly property real baseWidth: rowRatio ? Math.min(referenceWidth, pageHeight / rowRatio) : referenceWidth
    readonly property real sheetWidth: baseWidth * effectiveZoom
    readonly property real rowWidth: sheetWidth * columns + (columns === 2 ? 12 : 0)
    readonly property real rowHeight: sheetWidth * rowRatio
    function imageUrl(index, trimEnabled = trim) {
        const options = [tone, brightness, contrast, documentLayer, gamma, temperature];
        return "image://pages/" + [book.serial, index, turns, Number(trimEnabled)].concat(options).join("/");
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
    // A larger viewport can temporarily eliminate the scroll range.
    property real savedY: 0
    property real savedX: 0
    function fraction() {
        if (mode && scroll.contentHeight <= scroll.height)
            return savedY;
        if (mode)
            return scroll.contentY / Math.max(1, scroll.contentHeight - scroll.height);
        return Math.max(0, (scroll.contentY - pageTop(page)) / (pageTop(page + 1) - pageTop(page)));
    }
    function horizontal() {
        if (scroll.contentWidth <= scroll.width)
            return savedX;
        return scroll.contentX / Math.max(1, scroll.contentWidth - scroll.width);
    }
    function jump(i, f = 0, x = 0) {
        if (i < 0 || i >= count)
            return;
        if (previewOverlay)
            previewOverlay.dismissPreview();
        seeker.previewing = false;
        pendingHit = null;
        searchAnchor = null;
        returnPending = false;
        returnTimer.stop();
        if (i !== highlightNoticePage)
            highlightTimer.stop();
        previousZoom = null;
        scroll.cancelFlick();
        motion.elapsed = 0;
        const oldColumns = columns, oldRatio = rowRatio;
        selected = i;
        if (ready && mode && (oldColumns !== columns || oldRatio !== rowRatio))
            refitLayout();
        userActivity();
        savedX = x;
        savedY = f;
        let limit = Math.max(0, scroll.contentHeight - scroll.height);
        scroll.contentY = mode ? f * limit : Math.min(limit, pageTop(i) + f * (pageTop(i + 1) - pageTop(i)));
        scroll.contentX = Math.max(0, scroll.contentWidth - scroll.width) * x;
        if (!popupOpen)
            scroll.forceActiveFocus();
        if (ready)
            saveLater.restart();
    }
    function step(direction) {
        if (mode !== 2)
            jump(page + direction);
        else if (direction > 0)
            jump(first + columns);
        else if (first > 0)
            jump(Math.max(0, first - 2));
    }
    function changeCover(enabled) {
        const i = page, f = fraction();
        separateCover = enabled;
        refitLayout();
        // A re-pairing can move the selected page to the other side at high zoom.
        jump(i, f, columns === 1 ? .5 : i === first ? 0 : 1);
    }
    function configure(layout, rotation, z) {
        let i = page, f = layout === mode ? fraction() : 0;
        let x = scroll.contentWidth > scroll.width ? horizontal() : .5;
        fitKind = "";
        fittedZoom = 0;
        mode = layout;
        turns = (rotation + 4) % 4;
        zoom = Math.max(.5, Math.min(4, z));
        jump(i, f, x);
    }
    function bounded(value, max) {
        return Math.max(0, Math.min(value, max));
    }
    function setScale(z, kind) {
        fitKind = kind;
        fittedZoom = kind ? z : 0;
        zoom = Math.max(.5, Math.min(4, z));
    }
    // Preserve the point under the cursor. Page gaps stay 12 px at any zoom.
    function scaleAt(z, x, y, kind = "") {
        userActivity();
        scroll.cancelFlick();
        previousZoom = null;
        const i = mode ? first : locate(scroll.contentY + y);
        const oldTop = mode ? (scroll.contentHeight - rowHeight) / 2 : pageTop(i);
        const dy = (scroll.contentY + y - oldTop) / sheetWidth;
        const dx = (scroll.contentX + x - scroll.contentWidth / 2) / sheetWidth;
        setScale(z, kind);
        const top = mode ? (scroll.contentHeight - rowHeight) / 2 : pageTop(i);
        scroll.contentY = bounded(top + dy * sheetWidth - y, scroll.contentHeight - scroll.height);
        scroll.contentX = bounded(scroll.contentWidth / 2 + dx * sheetWidth - x, scroll.contentWidth - scroll.width);
        saveLater.restart();
    }
    readonly property real effectiveZoom: fittedZoom || zoom
    function relativeZoom(z, x, y) {
        if ((effectiveZoom <= .5 && z <= effectiveZoom) || (effectiveZoom >= 4 && z >= effectiveZoom))
            return;
        scaleAt(z, x, y);
    }
    readonly property var zoomSteps: [50, 60, 70, 80, 90, 100, 110, 125, 150, 175, 200, 250, 300, 350, 400]
    function adjust(direction) {
        const current = Math.round(effectiveZoom * 100);
        for (let i = direction > 0 ? 0 : zoomSteps.length - 1; i >= 0 && i < zoomSteps.length; i += direction) {
            if ((zoomSteps[i] - current) * direction > 0) {
                magnify(zoomSteps[i] / 100);
                return;
            }
        }
        magnify(direction > 0 ? 4 : .5);
    }
    function magnify(z) {
        scaleAt(z, scroll.width / 2, mode ? scroll.height / 2 : 0);
    }
    readonly property real fittedWidth: {
        const sheets = Math.max(1, Math.min(columns, count - first));
        return Math.max(1, (available - 12 * (sheets - 1)) / sheets);
    }
    function wholePageZoom(r) {
        return Math.min(fittedWidth, Math.max(1, scroll.height - 12) / r) / baseWidth;
    }
    // Refit on a change of page geometry, never on resize or manual zoom.
    function refitLayout() {
        if (fitKind)
            setScale(fitKind === "width" ? fittedWidth / baseWidth : wholePageZoom(rowRatio), fitKind);
    }
    function fitWidth(x = scroll.width / 2, y = mode ? scroll.height / 2 : 0) {
        scaleAt(fittedWidth / baseWidth, x, y, "width");
    }
    function fitPage() {
        const i = page;
        scaleAt(wholePageZoom(rowRatio || ratio(i)), scroll.width / 2, 0, "page");
        jump(i);
    }
    function smartAt(x, y) {
        if (!ready || popupOpen || loupe || y < 0 || y >= scroll.height)
            return;
        if (previousZoom) {
            const saved = previousZoom;
            fitKind = saved.fitKind;
            fittedZoom = saved.fittedZoom;
            zoom = saved.zoom;
            jump(saved.page, saved.fraction, saved.horizontal);
        } else {
            const saved = {
                fitKind: fitKind,
                fittedZoom: fittedZoom,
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
        if (ready && mode && panelsHidden !== hidden)
            scroll.cancelFlick();
        panelsHidden = hidden;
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
        if (toc.visible)
            toc.close();
        else
            toc.openNavigation();
    }
    function openSearch() {
        toc.openSearch();
    }
    function stepMatch(direction) {
        toc.stepMatch(direction);
    }
    function pageLabel(i) {
        const labels = book?.labels;
        const label = labels && labels[i];
        const n = String(i + 1);
        return label && label !== n ? label + " (" + n + ")" : n;
    }
    function targetPage(text) {
        const raw = text.trim();
        if (/^\d+%$/.test(raw)) {
            const value = Number(raw.slice(0, -1));
            return value <= 100 ? Math.round((count - 1) * value / 100) : -1;
        }
        return /^\d+$/.test(raw) && Number(raw) <= count ? Number(raw) - 1 : -1;
    }
    readonly property int chapterRemaining: {
        let start = -1, end = count;
        for (const entry of toc.entries) {
            if (entry.page <= page)
                start = Math.max(start, entry.page);
            else
                end = Math.min(end, entry.page);
        }
        return start >= 0 && end < count ? end - page - 1 : -1;
    }
    property var past: []
    property var future: []
    function exportNavigation() {
        return {
            past,
            future
        };
    }
    function importNavigation(state) {
        if (!state)
            return;
        // A reopened file can be shorter. Search hits belong to the old decoder.
        const valid = entry => entry.page >= 0 && entry.page < count;
        past = state.past.filter(valid);
        future = state.future.filter(valid);
        for (const entry of past.concat(future))
            entry.searchGeneration = -1;
    }
    readonly property bool canGoBack: past.length > 0
    readonly property bool canGoForward: future.length > 0
    property int searchGeneration: 0
    function position() {
        return {
            page,
            fraction: fraction(),
            horizontal: horizontal(),
            scale: effectiveZoom,
            searchGeneration,
            activeHit,
            searchAnchor,
            fit: fitKind
        };
    }
    function visit(i, notify = false) {
        if (i < 0 || i >= count)
            return;
        const origin = position();
        past = past.slice(-99).concat([origin]);
        future = [];
        playing = false;
        jump(i);
        if (i > first && mode === 2) {
            savedX = 1;
            scroll.contentX = Math.max(0, scroll.contentWidth - scroll.width);
        }
        if (notify && i !== origin.page) {
            if (navigationOpen)
                returnPending = true;
            else
                returnTimer.restart();
        }
    }
    function travel(forward) {
        const stack = forward ? future : past;
        if (!stack.length)
            return;
        const to = stack[stack.length - 1];
        const from = position();
        if (forward) {
            future = future.slice(0, -1);
            past = past.concat([from]);
        } else {
            past = past.slice(0, -1);
            future = future.concat([from]);
        }
        playing = false;
        selected = to.page;
        setScale(to.scale, to.fit);
        jump(to.page, to.fraction, to.horizontal);
        if (to.searchGeneration === searchGeneration) {
            toc.matchIndex = to.activeHit;
            searchAnchor = to.searchAnchor;
        }
    }
    readonly property int activeHit: toc.matchIndex
    readonly property var pageHits: {
        let result = {};
        if (toc.searchActive) {
            const hits = win.reader.matches;
            const zones = new Map();
            for (let i = 0; i < hits.length; ++i) {
                const hit = hits[i];
                if (!result[hit.page])
                    result[hit.page] = [];
                for (const rect of hit.rects) {
                    const key = [hit.page, rect.x, rect.y, rect.width, rect.height].join("/");
                    if (!zones.has(key)) {
                        const region = {
                            indices: [],
                            rect
                        };
                        zones.set(key, region);
                        result[hit.page].push(region);
                    }
                    zones.get(key).indices.push(i);
                }
            }
        }
        return result;
    }
    function project(box, crop) {
        let r = box;
        for (let i = 0; i < turns; ++i)
            r = Qt.rect(1 - r.y - r.height, r.x, r.height, r.width);
        if (!trim)
            return Qt.rect(r.x, r.y, r.width, r.height);
        return Qt.rect((r.x - crop.x) / crop.width, (r.y - crop.y) / crop.height, r.width / crop.width, r.height / crop.height);
    }
    component ScannedPage: Rectangle {
        required property PageOverlay overlay
    }
    property int highlightNoticePage: -1
    function visitMatch(index) {
        const hit = win.reader.matches[index];
        if (!hit)
            return;
        visit(hit.page);
        toc.matchIndex = index;
        if (!hit.rects.length) {
            if (highlightNoticePage === -1) {
                highlightNoticePage = hit.page;
                highlightTimer.start();
            }
            return;
        }
        highlightTimer.stop();
        const sheet = sheets.itemAt(hit.page) as Loader;
        if (trim && !(sheet.item as ScannedPage)?.overlay.hasCrop) {
            pendingHit = hit;
            return;
        }
        revealHit(hit, (sheet.item as ScannedPage)?.overlay.crop ?? Qt.rect(0, 0, 1, 1));
    }
    property var pendingHit: null
    function sheetLeft(index) {
        return (scroll.contentWidth - rowWidth) / 2 + (mode ? (index - first) * (sheetWidth + 12) : 0);
    }
    // Keep the temporary search offset out of the scroll history and saved book position.
    property var searchAnchor: null
    readonly property real searchOffset: {
        if (!searchAnchor || !toc.searchActive || !navigationCover)
            return 0;
        // A wrapped phrase may be wider than the space beside the drawer.
        const fits = searchAnchor.span * sheetWidth <= scroll.width - navigationCover;
        const start = sheetLeft(searchAnchor.page) + (fits ? searchAnchor.left : searchAnchor.firstLeft) * sheetWidth - scroll.contentX;
        const end = start + (fits ? searchAnchor.span : searchAnchor.firstWidth) * sheetWidth;
        const gap = Math.min(12, Math.max(0, (scroll.width - navigationCover - (end - start)) / 2));
        if (start < navigationCover + gap || end - start > scroll.width - navigationCover)
            return navigationCover + gap - start;
        return Math.min(0, scroll.width - gap - end);
    }
    function revealHit(hit, crop) {
        pendingHit = null;
        const sheet = sheets.itemAt(hit.page) as Loader;
        const box = project(hit.rects[0], crop);
        const top = mode ? 0 : sheet.y;
        scroll.contentY = bounded(Math.max(top, sheet.y + box.y * sheet.height - scroll.height / 3), scroll.contentHeight - scroll.height);
        // A phrase can span several word boxes, including on rotated pages.
        let left = box.x;
        let right = box.x + box.width;
        for (let i = 1; i < hit.rects.length; ++i) {
            const part = project(hit.rects[i], crop);
            left = Math.min(left, part.x);
            right = Math.max(right, part.x + part.width);
        }
        const span = right - left;
        const origin = sheetLeft(hit.page);
        const start = origin + left * sheet.width;
        const end = origin + right * sheet.width;
        // Keep the normal reading position if the entire match already fits.
        const target = end - start > scroll.width ? origin + (box.x + box.width / 2) * sheet.width - scroll.width / 2 : Math.max(end - scroll.width, Math.min(scroll.contentX, start));
        scroll.contentX = bounded(target, scroll.contentWidth - scroll.width);
        searchAnchor = {
            page: hit.page,
            firstLeft: box.x,
            firstWidth: box.width,
            left,
            span
        };
    }
    function followLink(point) {
        const p = scroll.contentItem.mapFromItem(null, point.scenePosition.x, point.scenePosition.y);
        const i = mode ? first + Number(columns === 2 && p.x >= scroll.contentWidth / 2) : locate(p.y);
        const sheet = sheets.itemAt(i) as Loader;
        if (!sheet || !sheet.item || !sheet.contains(Qt.point(p.x - sheet.x, p.y - sheet.y)))
            return false;
        const target = (sheet.item as ScannedPage).overlay.linkAt((p.x - sheet.x) / sheet.width, (p.y - sheet.y) / sheet.height);
        if (target < 0)
            return false;
        visit(target, true);
        return true;
    }
    Connections {
        target: win.reader
        function onSearchChanged() {
            ++view.searchGeneration;
            view.pendingHit = null;
            view.searchAnchor = null;
        }
        function onLayerMissing(serial, page, layer) {
            if (view.book && view.book.serial === serial) {
                view.missingLayers[page + "/" + layer] = true;
                view.missingLayersChanged();
            }
        }
        function onSmartZoom(position) {
            const point = scroll.mapFromItem(null, position.x, position.y);
            view.smartAt(point.x, point.y);
        }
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
        sequence: "Ctrl+="
        enabled: win.commands.zoomIn.enabled
        onActivated: win.commands.zoomIn.trigger()
    }
    function openSettings() {
        panel.open();
    }
    function focusNumber() {
        preview(Qt.BottomEdge);
        number.forceActiveFocus();
        number.selectAll();
    }
    function closePopups() {
        info.close();
        themeButton.closeMenu();
        tabs.closeMenu();
        speedMenu.close();
        panel.close();
        toc.close();
    }
    function goBack() {
        if (seeker.previewing) {
            seeker.previewing = false;
            return;
        }
        if (previewOverlay) {
            previewOverlay.dismissPreview();
            return;
        }
        if (number.activeFocus)
            scroll.forceActiveFocus();
        else if (info.visible)
            info.close();
        else if (tabs.menuVisible)
            tabs.closeMenu();
        else if (themeButton.menuVisible)
            themeButton.closeMenu();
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
            separateCover,
            pageTheme,
            turns,
            trim,
            brightness,
            contrast,
            documentLayer,
            gamma,
            temperature,
            speed,
            viewportFit: true,
            fitKind,
            fittedZoom
        });
    }
    Component.onCompleted: {
        book = win.reader.book;
        let d = book.display;
        mode = d.mode || 0;
        // Keep existing two-page sessions paired as they were before 1.1.12.
        separateCover = d.separateCover === undefined ? mode !== 2 : d.separateCover;
        pageTheme = d.pageTheme === 1 || d.pageTheme === 2 ? d.pageTheme : 0;
        turns = d.turns || 0;
        trim = !!d.trim;
        brightness = d.brightness || 0;
        contrast = d.contrast || 0;
        documentLayer = Math.max(0, Math.min(3, d.documentLayer || 0));
        gamma = Math.max(50, Math.min(150, d.gamma || 100));
        temperature = Math.max(-100, Math.min(100, d.temperature || 0));
        speed = d.speed || 40;
        fitKind = d.fitKind || "";
        fittedZoom = d.fittedZoom > 0 ? d.fittedZoom : 0;
        zoom = book.zoom;
        Qt.callLater(restore);
    }
    function restore() {
        // Legacy fits used a different base width. Convert once after the
        // saved page and viewport are known, before applying scroll offsets.
        selected = book.page;
        const legacy = book.display;
        if (mode && fitKind && !legacy.viewportFit)
            refitLayout();
        else if (!fittedZoom && legacy.widthFit)
            setScale(fittedWidth / baseWidth, "width");
        else if (!fittedZoom && !mode && legacy.fitRatio > 0)
            setScale(wholePageZoom(legacy.fitRatio), "page");
        jump(book.page, book.fraction, book.horizontal);
        ready = true;
    }
    onFullChanged: setPanelsHidden(false)
    readonly property bool canHidePanels: ready && full && win.active && !panelsHidden && !popupOpen && !win.menuActive && !headerHover.hovered && !footerHover.hovered && !seeking && !keyboardInBars() && !scroll.moving
    onCanHidePanelsChanged: {
        if (canHidePanels)
            idlePanels.restart();
        else
            idlePanels.stop();
    }
    function userActivity() {
        if (canHidePanels)
            idlePanels.restart();
    }
    Timer {
        id: idlePanels
        objectName: "idlePanels"
        interval: 5000
        onTriggered: if (view.canHidePanels)
            view.setPanelsHidden(true)
    }
    HoverHandler {
        enabled: view.canHidePanels
        onPointChanged: view.userActivity()
    }
    Timer {
        id: hidePreview
        interval: 1500
        onTriggered: {
            if (view.popupOpen || win.menuActive || headerHover.hovered || footerHover.hovered || view.seeking || view.keyboardInBars())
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
        running: view.playing && !view.seeking && !view.popupOpen && !win.menuActive && !win.blocked && !scroll.moving && Application.state === Qt.ApplicationActive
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
        readonly property bool multiple: win.reader.tabs.length > 1
        readonly property bool integrated: multiple && view.width >= 800
        readonly property int extra: multiple && !integrated ? 43 : 0
        implicitHeight: 56 + extra
        height: visible ? implicitHeight : 0
        color: win.kit.paper
        Rectangle {
            width: parent.width
            height: header.extra
            color: win.kit.soft
        }
        BookTabs {
            id: tabs
            separate: !header.integrated
            x: separate ? 10 : tools.x + titleArea.x
            y: separate ? 5 : (header.implicitHeight - height) / 2
            width: separate ? header.width - 20 : Math.max(0, titleArea.width - infoButton.width - 4)
        }
        RowLayout {
            id: tools
            anchors.fill: parent
            anchors.topMargin: header.extra + (view.width < 600 ? 7 : 10)
            anchors.margins: view.width < 600 ? 7 : 10
            spacing: view.width < 600 ? 1 : 5
            ActionButton {
                id: backButton
                glyph: "back"
                hint: qsTranslate("Reader", "К библиотеке")
                onClicked: win.commands.library.trigger()
            }
            Item {
                id: titleArea
                Layout.fillWidth: true
                Layout.minimumWidth: infoButton.width + 2 + fileName.x
                Layout.preferredHeight: infoButton.height
                Glyph {
                    id: privateIcon
                    visible: !header.integrated && win.reader.privateBook
                    anchors.verticalCenter: parent.verticalCenter
                    width: 16
                    height: 16
                    name: "lock"
                    ink: win.kit.muted
                    Accessible.role: Accessible.StaticText
                    Accessible.name: qsTranslate("Reader", "Без записи в историю")
                    HoverHandler {
                        id: privacyHover
                    }
                    ToolTip.visible: privacyHover.hovered
                    ToolTip.text: qsTranslate("Reader", "Без записи в историю")
                    ToolTip.delay: win.kit.tooltipDelay
                }
                Text {
                    id: fileName
                    objectName: "fileName"
                    anchors.verticalCenter: parent.verticalCenter
                    x: privateIcon.visible ? 21 : 0
                    visible: !header.integrated
                    width: Math.max(0, Math.min(implicitWidth, parent.width - x - infoButton.width - 2))
                    text: view.book ? view.book.title : ""
                    textFormat: Text.PlainText
                    elide: Text.ElideMiddle
                    color: win.kit.ink
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                }
                ActionButton {
                    id: infoButton
                    objectName: "infoButton"
                    x: header.integrated ? parent.width - width : fileName.x + fileName.width + 2
                    glyph: "info"
                    hint: qsTranslate("Reader", "Свойства документа")
                    ink: hovered || visualFocus ? win.kit.accent : win.kit.muted
                    onClicked: win.commands.properties.trigger()
                }
            }
            ReadingButton {
                objectName: "lensButton"
                glyph: "loupe"
                hint: view.loupe ? qsTranslate("Reader", "Закрыть лупу") : qsTranslate("Reader", "Лупа ×2")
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
                    hint: view.playing ? qsTranslate("Reader", "Пауза") : qsTranslate("Reader", "Автопрокрутка")
                    selected: view.playing
                    onClicked: {
                        view.loupe = false;
                        view.playing = !view.playing;
                    }
                }
                ActionButton {
                    objectName: "speedButton"
                    glyph: "speed"
                    hint: qsTranslate("Reader", "Скорость прокрутки")
                    implicitWidth: 24
                    onClicked: speedMenu.open()
                    Popup {
                        id: speedMenu
                        x: -110
                        y: parent.height + 6
                        padding: 14
                        background: Rectangle {
                            radius: 12
                            color: win.kit.paper
                            border.color: win.kit.line
                        }
                        Column {
                            spacing: 8
                            Text {
                                text: qsTranslate("Reader", "Скорость · ") + view.speed + qsTranslate("Reader", " пкс/с")
                                color: win.kit.ink
                                font.pixelSize: 14
                            }
                            Slider {
                                objectName: "speedSlider"
                                Accessible.name: qsTranslate("Reader", "Скорость прокрутки")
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
                color: win.kit.line
                Layout.leftMargin: 5
                Layout.rightMargin: 5
            }
            ReadingButton {
                glyph: "minus"
                enabled: view.effectiveZoom > .5
                hint: qsTranslate("Reader", "Уменьшить")
                onClicked: win.commands.zoomOut.trigger()
            }
            ReadingButton {
                text: Math.round(view.effectiveZoom * 100) + "%"
                hint: view.mode ? qsTranslate("Reader", "Вписать страницу") : qsTranslate("Reader", "По ширине")
                onClicked: view.mode ? view.fitPage() : view.fitWidth()
            }
            ReadingButton {
                objectName: "zoomInButton"
                glyph: "plus"
                enabled: view.effectiveZoom < 4
                hint: qsTranslate("Reader", "Увеличить")
                onClicked: win.commands.zoomIn.trigger()
            }
            ActionButton {
                objectName: "fullscreen"
                glyph: "full"
                hint: (view.full ? qsTranslate("Reader", "Выйти из полного экрана") : qsTranslate("Reader", "Полный экран")) + (Qt.platform.os === "osx" ? " · ⌃⌘F" : " · F11")
                onClicked: win.commands.full.trigger()
            }
            ThemeButton {
                id: themeButton
            }
            ActionButton {
                objectName: "display"
                glyph: "switches"
                hint: qsTranslate("Reader", "Настройки чтения")
                onClicked: win.commands.settings.trigger()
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
        readonly property real rangeX: view.mode ? Math.max(0, contentWidth - width) : 0
        readonly property real rangeY: view.mode ? Math.max(0, contentHeight - height) : 0
        onRangeXChanged: if (rangeX > 0)
            contentX = view.savedX * rangeX
        onRangeYChanged: if (rangeY > 0)
            contentY = view.savedY * rangeY
        onMovementStarted: {
            view.pendingHit = null;
            view.searchAnchor = null;
        }
        onContentHeightChanged: view.syncWidth()
        boundsBehavior: Flickable.StopAtBounds
        onContentYChanged: {
            // Flickable may clamp an offset before its new range is published.
            if (rangeY > 0 && rangeY === contentHeight - height)
                view.savedY = contentY / rangeY;
            if (view.previousWidth === view.sheetWidth)
                view.previousY = contentY;
            if (view.ready && !view.playing)
                saveLater.restart();
        }
        onContentXChanged: {
            if (rangeX > 0 && rangeX === contentWidth - width)
                view.savedX = contentX / rangeX;
            if (view.ready)
                saveLater.restart();
        }
        ScrollBar.vertical: ScrollBar {}
        ScrollBar.horizontal: ScrollBar {}
        Keys.onPressed: event => {
            if (win.editing || (event.modifiers & Qt.AltModifier))
                return;
            view.userActivity();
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
            onSingleTapped: point => {
                if (!view.popupOpen && !view.followLink(point) && !toc.visible)
                    view.setPanelsHidden(!view.panelsHidden);
            }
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
            id: sheets
            model: view.count
            delegate: Loader {
                id: sheet
                required property int index
                x: view.sheetLeft(index) + view.searchOffset
                y: view.mode ? (scroll.contentHeight - height) / 2 : view.pageTop(index)
                width: view.sheetWidth
                height: view.ratio(index) * width
                active: view.mode ? index >= view.first && index < view.first + view.columns : y + height >= scroll.contentY - 400 && y < scroll.contentY + scroll.height + 400
                sourceComponent: ScannedPage {
                    overlay: marks
                    color: view.tone === 1 ? "#1b2226" : "white"
                    Image {
                        id: scan
                        anchors.fill: parent
                        cache: false
                        asynchronous: true
                        sourceSize.width: Math.min(4096, Math.ceil(width * (view.loupe ? 2 : 1) * Screen.devicePixelRatio / 128) * 128)
                        source: view.imageUrl(sheet.index)
                    }
                    PageOverlay {
                        id: marks
                        anchors.fill: parent
                        viewer: view
                        pageIndex: sheet.index
                        visible: scan.status === Image.Ready
                    }
                    Text {
                        anchors.centerIn: parent
                        color: "#59716c"
                        visible: scan.status !== Image.Ready
                        text: scan.status === Image.Error ? qsTranslate("Reader", "Ошибка страницы") : String(sheet.index + 1)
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
            color: win.kit.accent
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
        text: qsTranslate("Reader", "Закрыть лупу")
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
        color: win.kit.accent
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
        implicitHeight: 50
        height: visible ? implicitHeight : 0
        color: win.kit.paper
        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 8
            ActionButton {
                objectName: "contents"
                glyph: "toc"
                selected: toc.visible
                hint: qsTranslate("Reader", "Навигация")
                onClicked: view.navigate()
            }
            ActionButton {
                visible: view.mode !== 0
                glyph: "previous"
                hint: qsTranslate("Reader", "Назад")
                enabled: view.first > 0
                onClicked: win.commands.previous.trigger()
            }
            TextField {
                id: number
                objectName: "pageNumber"
                Accessible.name: qsTranslate("Reader", "Номер страницы")
                Layout.preferredWidth: Math.min(115, Math.max(52, measure.width + 20))
                TextMetrics {
                    id: measure
                    font: number.font
                    text: view.pageLabel(view.page)
                }
                Layout.preferredHeight: 30
                horizontalAlignment: TextInput.AlignHCenter
                color: win.kit.ink
                font.pixelSize: 14
                background: Rectangle {
                    radius: 7
                    color: win.kit.soft
                    border.color: number.activeFocus ? win.kit.accent : "transparent"
                }
                property bool invalid: false
                ToolTip.visible: invalid && activeFocus
                ToolTip.text: qsTranslate("Reader", "Введите номер от 1 до %1 или процент от 0% до 100%").arg(view.count)
                onTextEdited: invalid = false
                onAccepted: {
                    const target = view.targetPage(text);
                    if (target < 0) {
                        invalid = true;
                        selectAll();
                    } else
                        view.visit(target);
                }
                onActiveFocusChanged: {
                    invalid = false;
                    if (activeFocus) {
                        text = String(view.page + 1);
                        selectAll();
                    }
                }
                Binding on text {
                    when: !number.activeFocus && !win.menuActive
                    value: view.pageLabel(view.page)
                    restoreMode: Binding.RestoreNone
                }
            }
            Text {
                text: "/ " + view.count
                color: win.kit.muted
            }
            Slider {
                id: progress
                objectName: "progressSlider"
                Layout.fillWidth: true
                Layout.minimumWidth: 40
                from: 0
                to: Math.max(1, view.count - 1)
                stepSize: 1
                value: view.page
                enabled: view.count > 1
                onMoved: view.jump(Math.round(value))
                onActiveFocusChanged: if (!activeFocus && view.seeking)
                    seeker.previewing = false

                // Keep native keyboard control. Only a pointer release commits a seek.
                MouseArea {
                    id: seeker
                    anchors.fill: parent
                    z: 1
                    hoverEnabled: true
                    property bool previewing: false
                    readonly property bool available: visible && enabled && win.active && view.ready && !view.popupOpen && !win.menuActive
                    readonly property real travel: Math.max(1, progress.availableWidth - progress.handle.width)
                    readonly property real offset: progress.leftPadding + progress.handle.width / 2
                    property real grabOffset: 0
                    readonly property real fraction: view.bounded((mouseX - offset - grabOffset) / travel, 1)
                    readonly property int target: Math.round(fraction * progress.to)
                    onAvailableChanged: if (!available)
                        previewing = false
                    onEntered: if (!pressed)
                        previewing = available
                    onPositionChanged: if (!pressed)
                        previewing = available && containsMouse
                    onExited: if (!pressed)
                        previewing = false
                    onPressed: {
                        const delta = mouseX - offset - progress.visualPosition * travel;
                        grabOffset = Math.abs(delta) <= progress.handle.width / 2 ? delta : 0;
                        progress.forceActiveFocus(Qt.MouseFocusReason);
                        scroll.cancelFlick();
                        previewing = available;
                    }
                    onCanceled: {
                        previewing = false;
                        grabOffset = 0;
                    }
                    onReleased: {
                        const destination = previewing ? target : view.page;
                        previewing = false;
                        grabOffset = 0;
                        if (destination !== view.page)
                            view.visit(destination);
                    }
                }
                background: Rectangle {
                    x: progress.leftPadding
                    y: (progress.height - height) / 2
                    width: progress.availableWidth
                    height: 4
                    radius: 2
                    color: win.kit.line
                    Rectangle {
                        width: parent.width * view.page / progress.to
                        height: 4
                        color: win.kit.accent
                        radius: 2
                    }
                }
                Rectangle {
                    visible: seeker.previewing && !seeker.pressed
                    x: seeker.offset + seeker.fraction * seeker.travel - radius
                    y: (progress.height - height) / 2
                    width: 6
                    height: 6
                    radius: 3
                    color: win.kit.accent
                }
                handle: Rectangle {
                    x: progress.leftPadding + (view.seeking ? seeker.fraction : progress.visualPosition) * seeker.travel
                    y: (progress.height - height) / 2
                    width: 12
                    height: 12
                    radius: 6
                    color: win.kit.accent
                }
            }
            ActionButton {
                visible: view.mode !== 0
                glyph: "next"
                hint: qsTranslate("Reader", "Вперёд")
                enabled: view.first + view.columns < view.count
                onClicked: win.commands.next.trigger()
            }
            Text {
                visible: !view.mode || view.width > 400
                HoverHandler {
                    id: chapterHover
                }
                ToolTip.visible: chapterHover.hovered && view.chapterRemaining >= 0
                ToolTip.delay: win.kit.tooltipDelay
                ToolTip.text: qsTranslate("Reader", "До конца главы · %1 стр.").arg(view.chapterRemaining)
                text: Math.round((view.page + 1) * 100 / Math.max(1, view.count)) + "%"
                color: win.kit.accent
                font.bold: true
            }
        }
    }
    PagePreview {
        objectName: "progressPreview"
        viewer: view
        pageIndex: seeker.previewing ? seeker.target : -1
        anchorPoint: Qt.point(progress.parent.x + progress.x + seeker.offset + seeker.fraction * seeker.travel, footer.y + footer.height / 2)
        link: false
        z: 4
    }
    TapHandler {
        acceptedButtons: Qt.BackButton | Qt.ForwardButton
        enabled: !view.popupOpen
        onTapped: (point, button) => view.travel(button === Qt.ForwardButton)
    }
    Timer {
        id: highlightTimer
        interval: 4000
    }
    NotificationBar {
        objectName: "highlightNotice"
        visible: highlightTimer.running
        availableWidth: scroll.width - view.navigationCover
        anchors.horizontalCenter: scroll.horizontalCenter
        anchors.horizontalCenterOffset: view.navigationCover / 2
        anchors.bottom: scroll.bottom
        anchors.bottomMargin: 16
        message: qsTranslate("Reader", "На этой странице подсветка совпадений недоступна.")
    }
    property bool returnPending: false
    Timer {
        id: returnTimer
        interval: 5000
    }
    ActionButton {
        objectName: "returnPage"
        visible: returnTimer.running && view.canGoBack
        anchors.horizontalCenter: scroll.horizontalCenter
        anchors.bottom: scroll.bottom
        anchors.bottomMargin: 16
        glyph: "undo"
        ink: "white"
        primary: true
        text: qsTranslate("Reader", "Вернуться на страницу %1").arg(view.canGoBack ? view.past[view.past.length - 1].page + 1 : 0)
        background: Rectangle {
            radius: 10
            color: win.kit.notice
        }
        onClicked: view.travel(false)
    }
    ContentsPanel {
        id: toc
        viewer: view
        onClosed: {
            if (view.returnPending) {
                view.returnPending = false;
                returnTimer.restart();
            }
            if (!view.otherPopupOpen)
                scroll.forceActiveFocus();
        }
    }
}
