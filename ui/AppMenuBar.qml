import QtQuick
import QtQuick.Controls

MenuBar {
    id: bar
    objectName: "appMenus"
    readonly property var cmd: win.commands
    readonly property var viewer: win.activeViewer
    readonly property bool nativeBar: win.reader.nativeMenus
    readonly property bool windows: Qt.platform.os === "windows"
    readonly property bool openMenu: fileMenu.visible || viewMenu.visible || goMenu.visible || helpMenu.visible || windowMenu.visible
    property bool revealed: false
    property var priorFocus: null
    visible: nativeBar || revealed
    height: nativeBar ? 0 : windows ? 30 : 34
    padding: 3
    spacing: 1
    background: Rectangle {
        color: win.kit.paper
    }
    delegate: MenuBarItem {
        id: heading
        horizontalPadding: 10
        verticalPadding: 3
        height: bar.height - 6
        font.pixelSize: bar.windows ? 13 : 14
        background: Rectangle {
            radius: 5
            color: heading.highlighted || heading.hovered ? win.kit.soft : "transparent"
        }
    }

    function toggle() {
        if (nativeBar)
            return;
        if (revealed) {
            for (let i = 0; i < count; ++i)
                menuAt(i).dismiss();
            revealed = false;
        } else if (cmd.available) {
            priorFocus = win.activeFocusItem;
            revealed = true;
            itemAt(0).forceActiveFocus(Qt.MenuBarFocusReason);
            (itemAt(0) as MenuBarItem).triggered();
        }
    }
    onRevealedChanged: {
        if (!revealed && priorFocus && cmd.available && !(win.activeFocusItem instanceof TextField))
            priorFocus.forceActiveFocus(Qt.MenuBarFocusReason);
    }
    function finish() {
        if (!openMenu)
            revealed = false;
    }
    onOpenMenuChanged: if (!openMenu && revealed)
        Qt.callLater(finish)

    component Entry: MenuItem {
        id: entry
        height: bar.windows ? 30 : 32
        font.pixelSize: bar.windows ? 13 : 14
        horizontalPadding: 10
        opacity: enabled ? 1 : .45
        background: Rectangle {
            radius: 5
            color: entry.highlighted ? win.kit.soft : "transparent"
            Rectangle {
                visible: bar.windows && entry.highlighted
                width: 3
                height: 16
                radius: 2
                anchors.verticalCenter: parent.verticalCenter
                color: win.kit.accent
            }
        }
    }
    component PageEntry: Entry {
        required property string hint
        Label {
            visible: !bar.nativeBar
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: parent.hint
            color: win.kit.ink
            font.pixelSize: bar.windows ? 13 : 14
        }
    }
    component Section: Menu {
        width: 274
        padding: 6
        margins: 3
        delegate: Entry {}
        background: Rectangle {
            radius: bar.windows ? 8 : 12
            color: win.kit.paper
            border.color: win.kit.line
        }
    }
    component Rule: MenuSeparator {
        padding: 4
        contentItem: Rectangle {
            implicitHeight: 1
            color: win.kit.line
        }
    }
    Section {
        id: fileMenu
        objectName: "fileMenu"
        title: qsTranslate("Reader", "Файл")
        Entry {
            action: bar.cmd.newTab
        }
        Entry {
            action: bar.cmd.open
        }
        Entry {
            action: bar.cmd.openPrivate
        }
        Section {
            id: recent
            objectName: "recentMenu"
            title: qsTranslate("Reader", "Открыть недавние")
            enabled: bar.cmd.available && count > 0
            width: 250
            Repeater {
                model: win.reader.recent.slice(0, 10)
                delegate: Entry {
                    required property var modelData
                    text: modelData.title.replace(/&/g, "&&")
                    onTriggered: win.openRecent(modelData)
                }
            }
        }
        Rule {}
        Entry {
            action: bar.cmd.closeTab
        }
        Entry {
            action: bar.cmd.library
        }
        Entry {
            action: bar.cmd.showFile
        }
        Entry {
            action: bar.cmd.properties
        }
        Rule {}
        Entry {
            id: settingsItem
            action: bar.cmd.preferences
        }
        Action {
            text: bar.cmd.mac ? qsTranslate("Reader", "Закрыть окно") : qsTranslate("Reader", "Выход")
            shortcut: bar.cmd.mac ? (win.reading ? "Ctrl+Shift+W" : "Ctrl+W") : bar.windows ? "Alt+F4" : "Ctrl+Q"
            enabled: !win.updates.transferring
            onTriggered: win.close()
        }
    }
    Section {
        id: viewMenu
        title: qsTranslate("Reader", "Вид")
        objectName: "viewMenu"
        Entry {
            action: bar.cmd.zoomIn
        }
        Entry {
            action: bar.cmd.zoomOut
        }
        Entry {
            action: bar.cmd.actualSize
        }
        Entry {
            action: bar.cmd.fitWidth
        }
        Entry {
            action: bar.cmd.fitPage
        }
        Rule {}
        Section {
            title: qsTranslate("Reader", "Режим страниц")
            enabled: bar.cmd.reading
            width: 184
            Repeater {
                model: [qsTranslate("Reader", "Лента"), qsTranslate("Reader", "Страница"), qsTranslate("Reader", "Разворот")]
                Entry {
                    required property int index
                    required property string modelData
                    text: modelData
                    autoExclusive: true
                    checkable: true
                    checked: !!bar.viewer && bar.viewer.mode === index
                    onTriggered: bar.viewer.configure(index, bar.viewer.turns, 1)
                }
            }
        }
        Section {
            title: qsTranslate("Reader", "Повернуть")
            enabled: bar.cmd.reading
            width: 190
            Entry {
                text: qsTranslate("Reader", "Влево на 90°")
                onTriggered: bar.viewer.configure(bar.viewer.mode, bar.viewer.turns - 1, bar.viewer.zoom)
            }
            Entry {
                text: qsTranslate("Reader", "Вправо на 90°")
                onTriggered: bar.viewer.configure(bar.viewer.mode, bar.viewer.turns + 1, bar.viewer.zoom)
            }
        }
        Entry {
            text: qsTranslate("Reader", "Убрать поля")
            enabled: bar.cmd.reading
            checkable: true
            checked: !!bar.viewer && bar.viewer.trim
            onTriggered: bar.viewer.trim = checked
        }
        Rule {}
        Section {
            title: qsTranslate("Reader", "Тема приложения")
            enabled: bar.cmd.available
            width: 185
            Repeater {
                model: win.themes
                Entry {
                    required property int index
                    required property string modelData
                    text: modelData
                    autoExclusive: true
                    checkable: true
                    checked: win.reader.theme === index
                    onTriggered: win.reader.theme = index
                }
            }
        }
        Entry {
            action: bar.cmd.settings
        }
        Rule {}
        Entry {
            action: bar.cmd.panels
        }
        Entry {
            action: bar.cmd.full
        }
    }
    Section {
        id: goMenu
        title: qsTranslate("Reader", "Переход")
        width: 290
        Entry {
            action: bar.cmd.back
        }
        Entry {
            action: bar.cmd.forward
        }
        Rule {}
        PageEntry {
            action: bar.cmd.previous
            hint: "←"
        }
        PageEntry {
            action: bar.cmd.next
            hint: "→"
        }
        Rule {}
        PageEntry {
            hint: "Home"
            action: Action {
                text: qsTranslate("Reader", "Первая страница")
                shortcut: bar.cmd.pageKeys ? "Home" : ""
                enabled: bar.cmd.reading && bar.viewer.page > 0
                onTriggered: bar.viewer.jump(0)
            }
        }
        PageEntry {
            hint: "End"
            action: Action {
                text: qsTranslate("Reader", "Последняя страница")
                shortcut: bar.cmd.pageKeys ? "End" : ""
                enabled: bar.cmd.reading && bar.viewer.page + 1 < bar.viewer.count
                onTriggered: bar.viewer.jump(bar.viewer.count - 1)
            }
        }
        Rule {}
        Entry {
            action: bar.cmd.number
        }
        Entry {
            action: bar.cmd.contents
        }
        Rule {}
        Entry {
            action: bar.cmd.find
        }
        Entry {
            action: bar.cmd.nextMatch
        }
        Entry {
            action: bar.cmd.previousMatch
        }
    }
    Section {
        id: windowMenu
        title: qsTranslate("Reader", "Окно")
        Entry {
            action: bar.cmd.nextTab
        }
        Entry {
            action: bar.cmd.previousTab
        }
        Rule {}
        Action {
            text: qsTranslate("Reader", "Свернуть")
            shortcut: bar.cmd.mac ? "Ctrl+M" : ""
            onTriggered: win.showMinimized()
        }
        Entry {
            text: win.visibility === Window.Maximized ? qsTranslate("Reader", "Восстановить") : qsTranslate("Reader", "Развернуть окно")
            onTriggered: win.visibility === Window.Maximized ? win.showNormal() : win.showMaximized()
        }
        Rule {}
        Entry {
            text: qsTranslate("Reader", "Все окна на передний план")
            onTriggered: win.bringForward()
        }
    }
    Section {
        id: helpMenu
        title: qsTranslate("Reader", "Справка")
        Entry {
            text: qsTranslate("Reader", "Сочетания клавиш")
            enabled: bar.cmd.available
            onTriggered: win.shortcuts()
        }
        Entry {
            text: qsTranslate("Reader", "Страница проекта")
            onTriggered: Qt.openUrlExternally("https://github.com/LeMarck/DjVuReader")
        }
        Rule {
            id: helpRule
        }
        Entry {
            id: updateItem
            action: bar.cmd.updates
        }
        Entry {
            id: aboutItem
            text: qsTranslate("Reader", "О программе DjVu Reader")
            onTriggered: win.aboutReader()
        }
    }
    Component.onCompleted: {
        if (!cmd.mac)
            takeMenu(3);
        if (nativeBar) {
            fileMenu.removeItem(settingsItem);
            helpMenu.removeItem(updateItem);
            helpMenu.removeItem(aboutItem);
            helpMenu.removeItem(helpRule);
        }
    }
}
