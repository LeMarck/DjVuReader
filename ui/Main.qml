import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

ApplicationWindow {
    id: win
    required property var reader
    visible: true
    width: 960
    height: 740
    minimumWidth: 480
    minimumHeight: 500
    readonly property bool night: reader.theme===1
    readonly property bool sepia: reader.theme===2
    readonly property color ink: night?"#f0f3f5":sepia?"#413423":"#19292c"
    readonly property color muted: night?"#a3b2b6":sepia?"#75634b":"#607177"
    readonly property color paper: night?"#202729":sepia?"#fff7e7":"#ffffff"
    readonly property color green: night?"#68dec5":sepia?"#925332":"#087867"
    readonly property color tint: night?"#2c4945":sepia?"#f3dfbf":"#e0f3ed"
    readonly property color line: night?"#354044":sepia?"#e2d4ba":"#dfe6e7"
    readonly property color soft: night?"#2b3437":sepia?"#f1e5ce":"#eef2f3"
    readonly property bool reading: !!reader.book.path
    color: reading ? (night?"#121618":"#e5eaec") : (night?"#171d20":sepia?"#f7efdf":"#f8fafa")
    palette.window: paper
    palette.windowText: ink
    palette.text: ink
    palette.highlight: green
    palette.base: paper
    palette.button: soft
    palette.buttonText: ink
    title: reading ? reader.book.title+" · DjVu Reader" : "DjVu Reader"
    FileDialog {
        id: picker
        title: "Открыть книгу"
        nameFilters: ["DjVu (*.djvu *.djv *.DJVU *.DJV)", "Все файлы (*)"]
        onAccepted: win.reader.open(selectedFile)
    }
    function choose(){ picker.open() }
    property bool wasMaximized: false
    function toggleFull(){
        if(visibility===Window.FullScreen){
            if(wasMaximized) showMaximized()
            else showNormal()
        } else {
            wasMaximized=visibility===Window.Maximized
            showFullScreen()
        }
    }
    Shortcut { sequence: "F11"; enabled: win.reading; onActivated: win.toggleFull() }
    function leave(){
        if(visibility===Window.FullScreen) toggleFull()
        if(view.item) view.item.persist()
        reader.back()
    }
    Shortcut { sequences: [ StandardKey.Open ]; enabled: !win.reading && !win.reader.busy; onActivated: win.choose() }
    Shortcut { sequence: "Escape"; enabled: win.reading; onActivated: view.item.goBack() }
    Shortcut { sequence: "Back"; enabled: win.reading; onActivated: view.item.goBack() }
    onClosing: if(view.item) view.item.persist()
    Connections {
        target: Qt.application
        function onStateChanged(){ if(view.item) view.item.persist() }
    }
    Loader { anchors.fill: parent; active: !win.reading; sourceComponent: Library {} }
    Loader { id: view; anchors.fill: parent; active: win.reading; sourceComponent: Viewer {} }
}
