import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

ApplicationWindow {
    id: win
    required property var reader
    visible: true
    width: 960
    height: 740
    minimumWidth: 320
    minimumHeight: 430
    readonly property bool night: reader.dark
    readonly property color ink: night?"#f1f4ef":"#192d2a"
    readonly property color muted: night?"#a8bdb8":"#59716c"
    readonly property color paper: night?"#203331":"#ffffff"
    readonly property color green: night?"#80dbbf":"#167362"
    readonly property color tint: night?"#2d4944":"#e4f2ec"
    readonly property color line: night?"#39524c":"#dce6e1"
    readonly property bool reading: !!reader.book.path
    color: night?"#142321":"#f5f7f5"
    title: reading ? reader.book.title+" · DjVu Reader" : "DjVu Reader"
    FileDialog {
        id: picker
        title: "Открыть книгу"
        nameFilters: Qt.platform.os==="android" ? ["Все файлы (*)"] :
                     ["DjVu (*.djvu *.djv *.DJVU *.DJV)", "Все файлы (*)"]
        onAccepted: win.reader.open(selectedFile)
    }
    function choose(){ picker.open() }
    function leave(){
        if(view.item) view.item.persist()
        reader.back()
    }
    Shortcut { sequences: [ StandardKey.Open ]; enabled: !win.reading && !win.reader.busy; onActivated: win.choose() }
    Shortcut { sequence: "Escape"; enabled: win.reading; onActivated: view.item.goBack() }
    Shortcut { sequence: "Back"; enabled: win.reading; onActivated: view.item.goBack() }
    onClosing: close => {
        if(view.item) {
            view.item.persist()
            if(Qt.platform.os==="android"){close.accepted=false;view.item.goBack()}
        }
    }
    Connections {
        target: Qt.application
        function onStateChanged(){ if(view.item) view.item.persist() }
    }
    Loader { anchors.fill: parent; active: !win.reading; sourceComponent: Library {} }
    Loader { id: view; anchors.fill: parent; active: win.reading; sourceComponent: Viewer {} }
}
