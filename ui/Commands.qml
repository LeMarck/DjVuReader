import QtQuick
import QtQuick.Controls

QtObject {
    id: commands
    readonly property var viewer: win.activeViewer
    readonly property bool mac: Qt.platform.os === "osx"
    readonly property bool available: !win.blocked && !win.reader.busy && (!viewer || !viewer.popupOpen)
    readonly property bool bookReady: win.visible && win.visibility !== Window.Minimized && !!viewer && viewer.ready
    readonly property bool reading: available && bookReady
    readonly property bool navigating: bookReady && !win.blocked && !win.reader.busy && !viewer.otherPopupOpen
    readonly property Action newTab: Action {
        text: qsTranslate("Reader", "Новая вкладка")
        shortcut: "Ctrl+T"
        enabled: commands.reading
        onTriggered: win.leave()
    }
    readonly property Action closeTab: Action {
        text: qsTranslate("Reader", "Закрыть вкладку")
        shortcut: win.reading ? "Ctrl+W" : ""
        enabled: commands.reading
        onTriggered: win.closeTab(win.reader.activeTab)
    }
    readonly property Action nextTab: Action {
        text: qsTranslate("Reader", "Следующая вкладка")
        shortcut: commands.mac ? "Meta+Tab" : "Ctrl+Tab"
        enabled: commands.available && win.reader.tabs.length > 1
        onTriggered: win.cycleTab(1)
    }
    readonly property Action previousTab: Action {
        text: qsTranslate("Reader", "Предыдущая вкладка")
        shortcut: commands.mac ? "Meta+Shift+Tab" : "Ctrl+Shift+Tab"
        enabled: commands.nextTab.enabled
        onTriggered: win.cycleTab(-1)
    }
    readonly property Action open: Action {
        objectName: "openFileAction"
        text: qsTranslate("Reader", "Открыть…")
        shortcut: StandardKey.Open
        enabled: commands.available
        onTriggered: win.choose()
    }
    readonly property Action openPrivate: Action {
        objectName: "openPrivateAction"
        text: qsTranslate("Reader", "Открыть без записи в историю…")
        enabled: commands.available
        onTriggered: win.choose("", true)
    }
    readonly property Action preferences: Action {
        objectName: "settingsAction"
        text: qsTranslate("Reader", "Настройки…")
        shortcut: win.reader.nativeMenus ? "" : "Ctrl+,"
        enabled: commands.available
        onTriggered: win.showSettings()
    }
    readonly property Action updates: Action {
        objectName: "checkUpdatesAction"
        text: qsTranslate("Reader", "Проверить обновления…")
        enabled: commands.available
        onTriggered: win.checkUpdates(true)
    }
    readonly property Action library: Action {
        text: qsTranslate("Reader", "К библиотеке")
        enabled: commands.reading
        onTriggered: win.leave()
    }
    readonly property string revealTitle: mac ? qsTranslate("Reader", "Показать в Finder") : qsTranslate("Reader", "Показать в папке")
    function reveal(path) {
        if (!win.reader.reveal(path))
            win.explain(revealTitle, qsTranslate("Reader", "Файл недоступен."));
    }
    readonly property Action showFile: Action {
        text: commands.revealTitle
        enabled: commands.reading
        onTriggered: commands.reveal(win.reader.book.path)
    }
    readonly property Action properties: Action {
        text: qsTranslate("Reader", "Свойства документа…")
        shortcut: "Ctrl+I"
        enabled: commands.reading
        onTriggered: commands.viewer.openInfo()
    }
    readonly property Action zoomIn: Action {
        text: qsTranslate("Reader", "Увеличить")
        shortcut: "Ctrl++"
        enabled: commands.reading && commands.viewer.effectiveZoom < 4
        onTriggered: commands.viewer.adjust(1)
    }
    readonly property Action zoomOut: Action {
        text: qsTranslate("Reader", "Уменьшить")
        shortcut: "Ctrl+-"
        enabled: commands.reading && commands.viewer.effectiveZoom > .5
        onTriggered: commands.viewer.adjust(-1)
    }
    readonly property Action actualSize: Action {
        text: qsTranslate("Reader", "Исходный масштаб")
        shortcut: "Ctrl+0"
        enabled: commands.reading
        onTriggered: commands.viewer.magnify(1)
    }
    readonly property Action fitWidth: Action {
        objectName: "fitWidthAction"
        text: qsTranslate("Reader", "По ширине")
        enabled: commands.reading
        onTriggered: commands.viewer.fitWidth()
    }
    readonly property Action fitPage: Action {
        objectName: "fitPageAction"
        text: qsTranslate("Reader", "Вписать страницу")
        enabled: commands.reading
        onTriggered: commands.viewer.fitPage()
    }
    readonly property Action settings: Action {
        text: qsTranslate("Reader", "Настройки чтения…")
        enabled: commands.reading
        onTriggered: commands.viewer.openSettings()
    }
    readonly property Action panels: Action {
        text: viewer && viewer.panelsHidden ? qsTranslate("Reader", "Показать панели") : qsTranslate("Reader", "Скрыть панели")
        enabled: commands.reading
        shortcut: "F8"
        onTriggered: commands.viewer.setPanelsHidden(!commands.viewer.panelsHidden)
    }
    readonly property Action full: Action {
        text: win.visibility === Window.FullScreen ? qsTranslate("Reader", "Выйти из полного экрана") : qsTranslate("Reader", "На весь экран")
        shortcut: commands.mac ? "Meta+Ctrl+F" : "F11"
        enabled: commands.available && (commands.mac || commands.reading)
        onTriggered: win.toggleFull()
    }
    readonly property bool pageKeys: reading && win.reader.nativeMenus && !win.editing
    readonly property Action previous: Action {
        text: qsTranslate("Reader", "Предыдущая страница")
        shortcut: commands.pageKeys ? "Left" : ""
        enabled: commands.reading && (commands.viewer.mode ? commands.viewer.first : commands.viewer.page) > 0
        onTriggered: commands.viewer.step(-1)
    }
    readonly property Action next: Action {
        text: qsTranslate("Reader", "Следующая страница")
        shortcut: commands.pageKeys ? "Right" : ""
        enabled: commands.reading && (commands.viewer.mode ? commands.viewer.first : commands.viewer.page) + commands.viewer.columns < commands.viewer.count
        onTriggered: commands.viewer.step(1)
    }
    readonly property Action number: Action {
        text: qsTranslate("Reader", "Перейти к странице…")
        enabled: commands.reading
        onTriggered: commands.viewer.focusNumber()
    }
    readonly property Action contents: Action {
        text: qsTranslate("Reader", "Навигация")
        enabled: commands.reading
        onTriggered: commands.viewer.navigate()
    }
    readonly property Action back: Action {
        text: qsTranslate("Reader", "Назад")
        shortcut: commands.mac ? "Ctrl+[" : "Alt+Left"
        enabled: commands.navigating && commands.viewer.canGoBack
        onTriggered: commands.viewer.travel(false)
    }
    readonly property Action forward: Action {
        text: qsTranslate("Reader", "Вперёд")
        shortcut: commands.mac ? "Ctrl+]" : "Alt+Right"
        enabled: commands.navigating && commands.viewer.canGoForward
        onTriggered: commands.viewer.travel(true)
    }
    readonly property Action find: Action {
        text: qsTranslate("Reader", "Найти в книге")
        shortcut: StandardKey.Find
        enabled: commands.navigating
        onTriggered: commands.viewer.openSearch()
    }
    readonly property Action nextMatch: Action {
        text: qsTranslate("Reader", "Следующее совпадение")
        shortcut: commands.mac ? "Ctrl+G" : "F3"
        enabled: commands.navigating && win.reader.matches.length > 0
        onTriggered: commands.viewer.stepMatch(1)
    }
    readonly property Action previousMatch: Action {
        text: qsTranslate("Reader", "Предыдущее совпадение")
        shortcut: commands.mac ? "Ctrl+Shift+G" : "Shift+F3"
        enabled: commands.nextMatch.enabled
        onTriggered: commands.viewer.stepMatch(-1)
    }
}
