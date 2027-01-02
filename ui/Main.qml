import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

ApplicationWindow {
    id: win
    property int firstVisibleTab: 0
    // Navigation stacks belong to an open tab, including private tabs, never to the file.
    readonly property var navigationByTab: new Map()
    readonly property var activeViewer: view.item
    required property var reader
    required property var updates
    readonly property bool updatePanelVisible: updatePanel.visible
    readonly property Commands commands: Commands {}
    readonly property bool blocked: updatePanel.visible || picker.visible || message.visible || helpPanel.visible || settingsPanel.visible || reloadPanel.visible
    readonly property bool menuActive: menus.openMenu || menus.revealed
    readonly property bool editing: activeFocusItem instanceof TextField
    menuBar: AppMenuBar {
        id: menus
    }
    readonly property bool applicationMenuEnabled: commands.available
    function requestUpdateCheck() {
        commands.updates.trigger();
    }
    function bringForward() {
        if (active && visible && visibility !== Window.Minimized)
            return;
        if (!visible || visibility === Window.Minimized)
            showNormal();
        raise();
        requestActivate();
    }
    function explain(heading, detail) {
        bringForward();
        message.title = heading;
        message.text = detail;
        message.open();
    }
    function aboutReader() {
        bringForward();
        helpPanel.show(true);
    }
    function shortcuts() {
        bringForward();
        helpPanel.show(false);
    }
    function showSettings() {
        if (commands.available) {
            bringForward();
            settingsPanel.open();
        }
    }
    SettingsPanel {
        id: settingsPanel
    }
    Timer {
        interval: 0
        running: win.reader.fileChanged && win.commands.reading && !win.menuActive
        onTriggered: {
            if (win.reader.fileChanged && win.commands.reading && !win.menuActive) {
                win.activeViewer.playing = false;
                reloadPanel.open();
            }
        }
    }
    ReloadPanel {
        id: reloadPanel
    }
    HelpPanel {
        id: helpPanel
    }
    MessageDialog {
        id: message
        objectName: "readerMessage"
        buttons: MessageDialog.Ok
    }
    Connections {
        target: win.reader
        function onLanguageChanged() {
            if (win.reader.error)
                win.reader.error = "";
            win.updates.clearError();
        }
        function onMenuRequested() {
            menus.toggle();
        }
        function onReplacingBook(saveCurrent) {
            if (saveCurrent && win.activeViewer) {
                win.activeViewer.persist();
                win.navigationByTab.set(win.reader.book.tabId, win.activeViewer.exportNavigation());
            }
            reloadPanel.close();
            view.switching = true;
        }
        function onTabsChanged() {
            const ids = new Set(win.reader.tabs.map(tab => tab.tabId));
            win.navigationByTab.forEach((state, id) => {
                if (!ids.has(id))
                    win.navigationByTab.delete(id);
            });
        }
        function onChanged() {
            if (!win.reader.busy)
                view.switching = false;
        }
    }
    readonly property string openError: reading && !reader.busy ? reader.error : ""
    onOpenErrorChanged: {
        if (openError)
            explain(qsTranslate("Reader", "Не удалось открыть книгу"), openError);
    }
    onVisibleChanged: {
        if (!visible && activeViewer)
            activeViewer.playing = false;
    }
    onActiveChanged: {
        if (active)
            reader.refreshHistory();
        else if (activeViewer)
            activeViewer.playing = false;
    }
    property bool manualCheck: false
    property bool pendingOffer: false
    Timer {
        interval: 0
        running: win.visible && win.visibility !== Window.Minimized && win.pendingOffer && !win.reader.busy && !win.blocked && !win.menuActive && (!win.reading || (win.activeViewer && win.activeViewer.ready))
        onTriggered: {
            win.pendingOffer = false;
            if (!win.manualCheck && win.updates.version)
                updatePanel.open();
        }
    }
    function showUpdates() {
        checkUpdates(false);
    }
    function checkUpdates(refresh) {
        bringForward();
        manualCheck = true;
        pendingOffer = false;
        updatePanel.open();
        if (refresh || !updates.version)
            updates.check();
    }
    UpdatePanel {
        id: updatePanel
    }
    Connections {
        target: win.updates
        function onChanged() {
            if (win.updates.installing && win.activeViewer)
                win.activeViewer.persist();
        }
        function onAvailable() {
            // A user who closed a pending manual check has already dismissed it.
            if (!win.manualCheck && !updatePanel.visible)
                win.pendingOffer = true;
        }
    }
    visible: true
    width: 960
    height: 740
    minimumWidth: 480
    minimumHeight: 500
    Component.onCompleted: reader.watchGestures(win)
    readonly property var themes: [qsTranslate("Reader", "Светлая"), qsTranslate("Reader", "Тёмная"), qsTranslate("Reader", "Системная")]
    readonly property bool night: reader.theme === 1 || (reader.theme === 2 && reader.systemDark)
    readonly property ReaderStyle kit: ReaderStyle {
        night: win.night
    }
    readonly property bool reading: !!reader.book.path
    color: reading ? kit.pageBackground : kit.libraryBackground
    palette.window: kit.paper
    palette.windowText: kit.ink
    palette.text: kit.ink
    palette.highlight: kit.accent
    palette.base: kit.paper
    palette.button: kit.soft
    palette.buttonText: kit.ink
    title: reading ? reader.book.title + " · DjVu Reader" : "DjVu Reader"
    FileDialog {
        id: picker
        objectName: "filePicker"
        property bool withoutHistory: false
        title: withoutHistory ? win.commands.openPrivate.text : qsTranslate("Reader", "Открыть книгу")
        fileMode: previous || withoutHistory ? FileDialog.OpenFile : FileDialog.OpenFiles
        nameFilters: ["DjVu (*.djvu *.djv *.DJVU *.DJV)", qsTranslate("Reader", "Все файлы (*)")]
        property string previous: ""
        onAccepted: {
            if (previous)
                win.reader.relocate(selectedFile, previous);
            else if (!withoutHistory && selectedFiles.length > 1)
                win.openBooks(selectedFiles);
            else
                win.openSelection(selectedFile, withoutHistory);
            resetMode();
        }
        function resetMode() {
            previous = "";
            withoutHistory = false;
        }
        onRejected: resetMode()
    }
    function openRecent(row) {
        if (row.missing)
            choose(row.path);
        else
            openBook(row.url);
    }
    function choose(path, withoutHistory) {
        bringForward();
        picker.withoutHistory = !!withoutHistory;
        picker.previous = path || "";
        picker.open();
    }
    function selectTab(index) {
        if (!blocked && !reader.busy && index >= 0 && index < reader.tabs.length && index !== reader.activeTab)
            reader.selectTab(index);
    }
    function closeTab(index) {
        if (!blocked && !reader.busy)
            reader.closeTab(index);
    }
    function cycleTab(step) {
        const count = reader.tabs.length;
        if (count)
            selectTab(reader.activeTab < 0 ? reader.lastTab : (reader.activeTab + step + count) % count);
    }
    Instantiator {
        model: Math.min(9, win.reader.tabs.length)
        delegate: Shortcut {
            required property int index
            sequence: "Ctrl+" + (index + 1)
            enabled: win.commands.available
            onActivated: win.selectTab(index)
        }
    }
    DropArea {
        anchors.fill: parent
        enabled: win.reading && win.commands.available
        onEntered: drag => drag.accepted = drag.hasUrls
        onDropped: event => {
            if (event.hasUrls) {
                win.openBooks(event.urls);
                event.acceptProposedAction();
            }
        }
    }
    function openBooks(urls) {
        prepareOpen();
        reader.openFiles(urls);
    }
    function openBook(url) {
        openSelection(url, false);
    }
    function prepareOpen() {
        bringForward();
        if (activeViewer) {
            activeViewer.playing = false;
            activeViewer.persist();
        }
    }
    function openSelection(url, withoutHistory) {
        prepareOpen();
        if (withoutHistory)
            reader.openPrivate(url);
        else
            reader.open(url);
    }
    property bool wasMaximized: false
    function toggleFull() {
        if (visibility === Window.FullScreen) {
            if (wasMaximized)
                showMaximized();
            else
                showNormal();
        } else {
            wasMaximized = visibility === Window.Maximized;
            showFullScreen();
        }
    }
    function leave() {
        if (visibility === Window.FullScreen)
            toggleFull();
        if (win.activeViewer) {
            win.activeViewer.persist();
            navigationByTab.set(reader.book.tabId, win.activeViewer.exportNavigation());
        }
        reader.back();
    }
    Shortcut {
        sequence: "Escape"
        enabled: win.reading && !win.blocked && !win.menuActive && !win.reader.busy
        onActivated: win.activeViewer.goBack()
    }
    // Keep Option+Arrow available for word movement in macOS text fields.
    Shortcut {
        sequence: "Alt+Left"
        enabled: win.commands.mac && !win.editing && win.commands.back.enabled
        onActivated: win.commands.back.trigger()
    }
    Shortcut {
        sequence: "Alt+Right"
        enabled: win.commands.mac && !win.editing && win.commands.forward.enabled
        onActivated: win.commands.forward.trigger()
    }
    Shortcut {
        sequence: "Back"
        enabled: win.reading && !win.blocked && !win.menuActive && !win.reader.busy
        onActivated: win.activeViewer.goBack()
    }
    onClosing: close => {
        if (updates.transferring) {
            close.accepted = false;
            return;
        }
        reloadPanel.close();
        settingsPanel.close();
        helpPanel.close();
        updatePanel.close();
        if (win.activeViewer) {
            win.activeViewer.closePopups();
            win.activeViewer.playing = false;
            win.activeViewer.persist();
        }
    }
    Connections {
        target: Qt.application
        function onStateChanged() {
            if (win.activeViewer) {
                if (Application.state !== Qt.ApplicationActive)
                    win.activeViewer.playing = false;
                win.activeViewer.persist();
            }
        }
    }
    Loader {
        anchors.fill: parent
        active: !win.reading
        sourceComponent: Library {}
    }
    Loader {
        id: view
        anchors.fill: parent
        property bool switching: false
        active: win.reading && !switching
        sourceComponent: Viewer {}
        onLoaded: win.activeViewer.importNavigation(win.navigationByTab.get(win.reader.book.tabId) || null)
    }
}
