import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: panel
    objectName: "helpPanel"
    property bool about: true
    readonly property bool mac: win.commands.mac
    readonly property string modifier: mac ? "⌘" : "Ctrl"
    anchors.centerIn: parent
    width: Math.min(about ? 350 : 440, win.width - 28)
    height: about ? 296 : Math.min(win.height - 28, rows.implicitHeight + 80)
    padding: 0
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    function show(info) {
        about = info;
        open();
        list.contentY = 0;
        if (!info)
            list.forceActiveFocus();
    }
    background: Rectangle {
        color: win.paper
        border.color: win.line
        radius: 18
    }
    component LinkButton: ActionButton {
        required property string path
        ink: win.green
        onClicked: Qt.openUrlExternally("https://github.com/LeMarck/DjVuReader" + path)
    }
    Item {
        anchors.fill: parent
        visible: panel.about
        Accessible.name: "О программе DjVu Reader"
        Rectangle {
            height: 136
            width: parent.width
            radius: 18
            gradient: Gradient {
                GradientStop {
                    position: 0
                    color: win.night ? "#095a51" : "#bef3e8"
                }
                GradientStop {
                    position: 1
                    color: win.paper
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
                color: win.ink
                font.pixelSize: 23
                font.bold: true
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Версия " + Qt.application.version
                color: win.muted
                font.pixelSize: 14
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                topPadding: 8
                text: "Qt Quick · DjVuLibre"
                color: win.muted
                font.pixelSize: 13
            }
        }
        Rectangle {
            x: 22
            y: 230
            width: parent.width - 44
            height: 1
            color: win.line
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
                text: "Лицензия GPL  ↗"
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
            color: win.green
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
                    color: win.ink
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
                            color: separator ? "transparent" : win.soft
                            border.color: separator ? "transparent" : win.line
                            Text {
                                id: label
                                anchors.centerIn: parent
                                text: cap.modelData
                                color: cap.separator ? win.muted : win.ink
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
        color: win.line
    }
    Item {
        anchors.fill: parent
        visible: !panel.about
        Accessible.name: "Сочетания клавиш"
        Text {
            x: 22
            height: 60
            verticalAlignment: Text.AlignVCenter
            text: "Сочетания клавиш"
            font.bold: true
            font.pixelSize: 20
            color: win.ink
        }
        Divider {
            y: 60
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
                    title: "Приложение"
                    entries: [panel.mac ? ["Закрыть окно", "⌘ W"] : ["Меню приложения", "Alt"], ["Открыть книгу", panel.modifier + " O"], ["Найти книгу в библиотеке", panel.modifier + " F"], ["Свойства документа", panel.modifier + " I"]]
                }
                Divider {}
                KeyGroup {
                    title: "Чтение"
                    entries: [["Листать страницы", "← / →"], ["Прокрутить страницу", "↑ / ↓"], ["В начало или конец книги", "Home / End"], ["Скрыть или показать панели", "F8"], ["Фокус на верхнюю панель", "F6"], ["На весь экран", panel.mac ? "⌃ ⌘ F" : "F11"], ["Вернуться назад", "Esc"]]
                }
                Divider {}
                KeyGroup {
                    title: "Масштаб"
                    entries: [["Увеличить", panel.modifier + " +"], ["Уменьшить", panel.modifier + " −"], ["Исходный масштаб", panel.modifier + " 0"], ["По ширине", panel.modifier + " 1"], ["Вписать страницу", panel.modifier + " 2"]]
                }
            }
        }
    }
    ActionButton {
        id: dismissButton
        objectName: "helpClose"
        anchors.right: parent.right
        anchors.rightMargin: 14
        y: 13
        background: Rectangle {
            radius: 8
            color: dismissButton.hovered ? win.soft : win.paper
            opacity: panel.about ? .8 : 1
            border.color: dismissButton.visualFocus ? win.green : "transparent"
        }
        glyph: "close"
        hint: "Закрыть"
        onClicked: panel.close()
    }
}
