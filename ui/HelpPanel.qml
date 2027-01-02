import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

AppPopup {
    id: panel
    objectName: "helpPanel"
    property bool about: true
    readonly property bool mac: win.commands.mac
    readonly property string modifier: mac ? "⌘" : "Ctrl"
    width: Math.min(about ? 350 : 440, win.width - 28)
    height: about ? 296 : Math.min(win.height - 28, rows.implicitHeight + 80)

    function show(info) {
        about = info;
        open();
        list.contentY = 0;
        if (!info)
            list.forceActiveFocus();
    }
    component LinkButton: ActionButton {
        required property string path
        ink: win.kit.accent
        onClicked: Qt.openUrlExternally("https://github.com/LeMarck/DjVuReader" + path)
    }
    Item {
        anchors.fill: parent
        visible: panel.about
        Accessible.name: qsTranslate("Reader", "О программе DjVu Reader")
        Rectangle {
            height: 136
            width: parent.width
            radius: win.kit.dialogRadius
            gradient: Gradient {
                GradientStop {
                    position: 0
                    color: win.night ? "#095a51" : "#bef3e8"
                }
                GradientStop {
                    position: 1
                    color: win.kit.paper
                }
            }
            LibraryPattern {
                compact: true
                dragging: false
                night: win.night
                verticalFade: true
                opacity: .27
            }
        }
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 24
            spacing: 9
            Image {
                objectName: "aboutIcon"
                anchors.horizontalCenter: parent.horizontalCenter
                width: 90
                height: 90
                source: "qrc:/icons/DjVuReader.png"
                mipmap: true
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "DjVu Reader"
                color: win.kit.ink
                font.pixelSize: 23
                font.bold: true
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTranslate("Reader", "Версия ") + Qt.application.version
                color: win.kit.muted
                font.pixelSize: 14
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                topPadding: 8
                text: "Qt Quick · DjVuLibre"
                color: win.kit.muted
                font.pixelSize: 13
            }
        }
        Rectangle {
            x: 22
            y: 230
            width: parent.width - 44
            height: 1
            color: win.kit.line
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 243
            spacing: 10
            LinkButton {
                text: "GitHub  ↗"
                path: ""
            }
            LinkButton {
                text: qsTranslate("Reader", "Лицензия GPL  ↗")
                path: "/blob/main/LICENSE"
            }
        }
    }

    component KeyGroup: Column {
        required property string title
        required property var entries
        width: parent.width
        bottomPadding: 10
        Text {
            text: parent.title
            color: win.kit.accent
            font.pixelSize: 13
            font.weight: Font.DemiBold
            topPadding: 16
            bottomPadding: 6
        }
        Repeater {
            model: panel.about ? [] : parent.entries
            delegate: RowLayout {
                id: line
                required property var modelData
                width: parent.width
                height: 30
                Text {
                    Layout.fillWidth: true
                    text: line.modelData[0]
                    color: win.kit.ink
                    font.pixelSize: 14
                }
                Row {
                    spacing: 4
                    Repeater {
                        model: line.modelData[1].split(" ")
                        delegate: Rectangle {
                            id: cap
                            required property string modelData
                            readonly property bool separator: modelData === "/"
                            width: separator ? 10 : Math.max(25, label.implicitWidth + 12)
                            height: 24
                            radius: 6
                            color: separator ? "transparent" : win.kit.soft
                            border.color: separator ? "transparent" : win.kit.line
                            Text {
                                id: label
                                anchors.centerIn: parent
                                text: cap.modelData
                                color: cap.separator ? win.kit.muted : win.kit.ink
                                font.pixelSize: 13
                                font.weight: Font.Medium
                            }
                        }
                    }
                }
            }
        }
    }
    component Divider: Rectangle {
        width: parent.width
        height: 1
        color: win.kit.line
    }
    Item {
        anchors.fill: parent
        visible: !panel.about
        Accessible.name: qsTranslate("Reader", "Сочетания клавиш")
        DialogHeader {
            title: qsTranslate("Reader", "Сочетания клавиш")
            onDismissed: panel.close()
        }
        Flickable {
            id: list
            objectName: "shortcutList"
            anchors.fill: parent
            anchors.topMargin: 61
            anchors.bottomMargin: 10
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            contentHeight: rows.implicitHeight + 8
            ScrollBar.vertical: ScrollBar {}
            Keys.onPressed: event => {
                const delta = {
                    [Qt.Key_Down]: 33,
                    [Qt.Key_Up]: -33,
                    [Qt.Key_PageDown]: height,
                    [Qt.Key_PageUp]: -height,
                    [Qt.Key_Home]: -contentHeight,
                    [Qt.Key_End]: contentHeight
                }[event.key];
                if (delta !== undefined) {
                    contentY = Math.max(0, Math.min(contentHeight - height, contentY + delta));
                    event.accepted = true;
                }
            }
            Column {
                id: rows
                width: list.width - 44
                x: 22
                KeyGroup {
                    title: qsTranslate("Reader", "Приложение")
                    entries: [panel.mac ? [qsTranslate("Reader", "Закрыть окно"), win.reading ? "⇧ ⌘ W" : "⌘ W"] : [qsTranslate("Reader", "Меню приложения"), "Alt"], [qsTranslate("Reader", "Открыть книгу"), panel.modifier + " O"], [qsTranslate("Reader", "Настройки"), panel.modifier + " ,"], [qsTranslate("Reader", "Вставить файл в библиотеке"), panel.modifier + " V"], [qsTranslate("Reader", "Найти книгу в библиотеке"), panel.modifier + " F"], [qsTranslate("Reader", "Свойства документа"), panel.modifier + " I"]]
                }
                Divider {}
                KeyGroup {
                    title: qsTranslate("Reader", "Вкладки")
                    entries: {
                        const shortcuts = [];
                        if (win.reading)
                            shortcuts.push([win.commands.newTab.text, panel.modifier + " T"], [win.commands.closeTab.text, panel.modifier + " W"]);
                        shortcuts.push([win.commands.nextTab.text, panel.mac ? "⌃ Tab" : "Ctrl Tab"], [win.commands.previousTab.text, panel.mac ? "⌃ ⇧ Tab" : "Ctrl Shift Tab"]);
                        shortcuts.push([qsTranslate("Reader", "Выбрать вкладку"), panel.modifier + " 1–9"]);
                        return shortcuts;
                    }
                }
                Divider {}
                KeyGroup {
                    title: qsTranslate("Reader", "Чтение")
                    entries: [[qsTranslate("Reader", "Листать страницы"), "← / →"], [qsTranslate("Reader", "Прокрутить страницу"), "↑ / ↓"], [qsTranslate("Reader", "В начало или конец книги"), "Home / End"], [qsTranslate("Reader", "Скрыть или показать панели"), "F8"], [qsTranslate("Reader", "Фокус на верхнюю панель"), "F6"], [qsTranslate("Reader", "На весь экран"), panel.mac ? "⌃ ⌘ F" : "F11"], [qsTranslate("Reader", "Вернуться назад"), "Esc"]]
                }
                Divider {}
                KeyGroup {
                    title: win.commands.contents.text
                    entries: [[win.commands.back.text, panel.mac ? "⌘ [" : "Alt ←"], [win.commands.forward.text, panel.mac ? "⌘ ]" : "Alt →"], [win.commands.find.text, panel.modifier + " F"], [win.commands.nextMatch.text, panel.mac ? "⌘ G" : "F3"], [win.commands.previousMatch.text, panel.mac ? "⇧ ⌘ G" : "Shift F3"]]
                }
                Divider {}
                KeyGroup {
                    title: qsTranslate("Reader", "Масштаб")
                    entries: [[qsTranslate("Reader", "Увеличить"), panel.modifier + " +"], [qsTranslate("Reader", "Уменьшить"), panel.modifier + " −"], [qsTranslate("Reader", "Исходный масштаб"), panel.modifier + " 0"]]
                }
            }
        }
    }
    ActionButton {
        id: dismissButton
        visible: panel.about
        objectName: "helpClose"
        anchors.right: parent.right
        anchors.rightMargin: 14
        y: 13
        background: Rectangle {
            radius: 8
            color: dismissButton.hovered ? win.kit.soft : win.kit.paper
            opacity: panel.about ? .8 : 1
            border.color: dismissButton.visualFocus ? win.kit.accent : "transparent"
        }
        glyph: "close"
        hint: qsTranslate("Reader", "Закрыть")
        onClicked: panel.close()
    }
}
