import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

ApplicationWindow {
    id: win
    readonly property Viewer activeViewer: view.item as Viewer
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
            if (saveCurrent && win.activeViewer)
                win.activeViewer.persist();
            reloadPanel.close();
            view.switching = true;
        }
        function onChanged() {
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
        nameFilters: ["DjVu (*.djvu *.djv *.DJVU *.DJV)", qsTranslate("Reader", "Все файлы (*)")]
        property string previous: ""
        onAccepted: {
            if (previous)
                win.reader.relocate(selectedFile, previous);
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
    function openBook(url) {
        openSelection(url, false);
    }
    function openSelection(url, withoutHistory) {
        bringForward();
        if (activeViewer) {
            activeViewer.playing = false;
            activeViewer.persist();
        }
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
        if (win.activeViewer)
            win.activeViewer.persist();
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
    }
}
