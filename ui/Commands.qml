import QtQuick
import QtQuick.Controls

QtObject {
    id: commands
    readonly property var viewer: win.activeViewer
    readonly property bool mac: Qt.platform.os === "osx"
    readonly property bool available: !win.blocked && !win.reader.busy && (!viewer || !viewer.popupOpen)
    readonly property bool reading: available && win.visible && win.visibility !== Window.Minimized && !!viewer && viewer.ready
    readonly property Action open: Action {
        objectName: "openFileAction"
        text: "Открыть…"
        shortcut: StandardKey.Open
        enabled: commands.available
        onTriggered: win.choose()
    }
    readonly property Action updates: Action {
        objectName: "checkUpdatesAction"
        text: "Проверить обновления…"
        enabled: commands.available
        onTriggered: win.checkUpdates(true)
    }
    readonly property Action library: Action {
        text: "К библиотеке"
        enabled: commands.reading
        onTriggered: win.leave()
    }
    readonly property string revealTitle: mac ? "Показать в Finder" : "Показать в папке"
    function reveal(path) {
        if (!win.reader.reveal(path))
            win.explain(revealTitle, "Файл недоступен.");
    }
    readonly property Action showFile: Action {
        text: commands.revealTitle
        enabled: commands.reading
        onTriggered: commands.reveal(win.reader.book.path)
    }
    readonly property Action properties: Action {
        text: "Свойства документа…"
        shortcut: "Ctrl+I"
        enabled: commands.reading
        onTriggered: commands.viewer.openInfo()
    }
    readonly property Action zoomIn: Action {
        text: "Увеличить"
        shortcut: "Ctrl++"
        enabled: commands.reading && commands.viewer.effectiveZoom < 4
        onTriggered: commands.viewer.adjust(1.2)
    }
    readonly property Action zoomOut: Action {
        text: "Уменьшить"
        shortcut: "Ctrl+-"
        enabled: commands.reading && commands.viewer.effectiveZoom > .5
        onTriggered: commands.viewer.adjust(1 / 1.2)
    }
    readonly property Action actualSize: Action {
        text: "Исходный масштаб"
        shortcut: "Ctrl+0"
        enabled: commands.reading
        onTriggered: commands.viewer.magnify(1)
    }
    readonly property Action fitWidth: Action {
        text: "По ширине"
        shortcut: "Ctrl+1"
        enabled: commands.reading
        onTriggered: commands.viewer.fitWidth()
    }
    readonly property Action fitPage: Action {
        text: "Вписать страницу"
        shortcut: "Ctrl+2"
        enabled: commands.reading
        onTriggered: commands.viewer.fitPage()
    }
    readonly property Action settings: Action {
        text: "Настройки чтения…"
        enabled: commands.reading
        onTriggered: commands.viewer.openSettings()
    }
    readonly property Action panels: Action {
        text: viewer && viewer.panelsHidden ? "Показать панели" : "Скрыть панели"
        enabled: commands.reading
        shortcut: "F8"
        onTriggered: commands.viewer.setPanelsHidden(!commands.viewer.panelsHidden)
    }
    readonly property Action full: Action {
        text: win.visibility === Window.FullScreen ? "Выйти из полного экрана" : "На весь экран"
        shortcut: commands.mac ? "Meta+Ctrl+F" : "F11"
        enabled: commands.available && (commands.mac || commands.reading)
        onTriggered: win.toggleFull()
    }
    readonly property bool pageKeys: reading && win.reader.nativeMenus && !win.editing
    readonly property Action previous: Action {
        text: "Предыдущая страница"
        shortcut: commands.pageKeys ? "Left" : ""
        enabled: commands.reading && (commands.viewer.mode ? commands.viewer.first : commands.viewer.page) > 0
        onTriggered: commands.viewer.step(-1)
    }
    readonly property Action next: Action {
        text: "Следующая страница"
        shortcut: commands.pageKeys ? "Right" : ""
        enabled: commands.reading && (commands.viewer.mode ? commands.viewer.first : commands.viewer.page) + commands.viewer.columns < commands.viewer.count
        onTriggered: commands.viewer.step(1)
    }
    readonly property Action number: Action {
        text: "Перейти к странице…"
        enabled: commands.reading
        onTriggered: commands.viewer.focusNumber()
    }
    readonly property Action contents: Action {
        text: "Содержание"
        enabled: commands.reading && commands.viewer.book.outline.length > 0
        onTriggered: commands.viewer.navigate()
    }
}
