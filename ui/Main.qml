import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

ApplicationWindow {
    id: win
    readonly property Viewer activeViewer: view.item as Viewer
    required property var reader
    required property var updates
    readonly property bool updatePanelVisible: updatePanel.visible
    property bool manualCheck: false
    property bool pendingOffer: false
    Timer {
        interval: 0
        running: win.pendingOffer && !win.reader.busy && !picker.visible && (!win.reading || (win.activeViewer && win.activeViewer.ready))
        onTriggered: {
            win.pendingOffer = false;
            if (!win.manualCheck && win.updates.version)
                updatePanel.open();
        }
    }
    function showUpdates() {
        manualCheck = true;
        pendingOffer = false;
        updatePanel.open();
        if (!updates.version)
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
    readonly property var themes: ["Светлая", "Тёмная", "Системная"]
    readonly property bool night: reader.theme === 1 || (reader.theme === 2 && reader.systemDark)
    readonly property color ink: night ? "#f0f3f5" : "#19292c"
    readonly property color muted: night ? "#a3b2b6" : "#607177"
    readonly property color paper: night ? "#202729" : "#ffffff"
    readonly property color green: night ? "#68dec5" : "#087867"
    readonly property color tint: night ? "#2c4945" : "#e0f3ed"
    readonly property color line: night ? "#354044" : "#dfe6e7"
    readonly property color soft: night ? "#2b3437" : "#eef2f3"
    readonly property bool reading: !!reader.book.path
    color: reading ? (night ? "#121618" : "#e5eaec") : (night ? "#171d20" : "#f8fafa")
    palette.window: paper
    palette.windowText: ink
    palette.text: ink
    palette.highlight: green
    palette.base: paper
    palette.button: soft
    palette.buttonText: ink
    title: reading ? reader.book.title + " · DjVu Reader" : "DjVu Reader"
    FileDialog {
        id: picker
        title: "Открыть книгу"
        nameFilters: ["DjVu (*.djvu *.djv *.DJVU *.DJV)", "Все файлы (*)"]
        onAccepted: win.reader.open(selectedFile)
    }
    function choose() {
        picker.open();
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
    Shortcut {
        sequences: [StandardKey.Close]
        enabled: Qt.platform.os === "osx"
        onActivated: win.close()
    }
    Shortcut {
        sequence: "Ctrl+M"
        enabled: Qt.platform.os === "osx"
        onActivated: win.showMinimized()
    }
    Shortcut {
        sequence: Qt.platform.os === "osx" ? "Meta+Ctrl+F" : "F11"
        enabled: (win.reading || Qt.platform.os === "osx") && !updatePanel.visible
        onActivated: win.toggleFull()
    }
    function leave() {
        if (visibility === Window.FullScreen)
            toggleFull();
        if (win.activeViewer)
            win.activeViewer.persist();
        reader.back();
    }
    Shortcut {
        sequences: [StandardKey.Open]
        enabled: !win.reading && !win.reader.busy && !updatePanel.visible
        onActivated: win.choose()
    }
    Shortcut {
        sequence: "Escape"
        enabled: win.reading && !updatePanel.visible
        onActivated: win.activeViewer.goBack()
    }
    Shortcut {
        sequence: "Back"
        enabled: win.reading && !updatePanel.visible
        onActivated: win.activeViewer.goBack()
    }
    onClosing: close => {
        if (updates.transferring) {
            close.accepted = false;
            return;
        }
        if (win.activeViewer) {
            win.activeViewer.playing = false;
            win.activeViewer.persist();
        }
    }
    Connections {
        target: Qt.application
        function onStateChanged() {
            if (win.activeViewer)
                win.activeViewer.persist();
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
        active: win.reading
        sourceComponent: Viewer {}
    }
}
