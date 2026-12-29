import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: home
    readonly property var api: win.reader
    readonly property var books: api.recent
    readonly property var results: {
        let query = search.text.trim().toLowerCase();
        return query ? books.filter(b => b.title.toLowerCase().includes(query)) : books;
    }
    readonly property bool compact: width < 680
    Shortcut {
        sequences: [StandardKey.Find]
        enabled: search.visible && !win.updatePanelVisible
        onActivated: {
            search.forceActiveFocus();
            search.selectAll();
        }
    }
    DropArea {
        id: drop
        enabled: !win.updatePanelVisible
        anchors.fill: parent
        onEntered: drag => drag.accepted = drag.hasUrls
        onDropped: event => {
            if (event.hasUrls) {
                home.api.open(event.urls[0]);
                event.acceptProposedAction();
            }
        }
    }
    ColumnLayout {
        width: Math.min(960, parent.width - (home.compact ? 40 : 96))
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 22
        anchors.bottomMargin: 16
        spacing: 18
        RowLayout {
            spacing: 10
            Rectangle {
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                radius: 10
                color: "#087968"
                Glyph {
                    name: "book"
                    ink: "white"
                    anchors.centerIn: parent
                }
            }
            Text {
                text: "Библиотека"
                font.pixelSize: home.compact ? 21 : 26
                font.weight: Font.Bold
                font.letterSpacing: -.25
                color: win.ink
                Layout.fillWidth: true
            }
            TextField {
                id: search
                objectName: "search"
                visible: home.books.length > 0
                Layout.preferredWidth: home.compact ? 134 : 242
                implicitHeight: 36
                placeholderText: home.compact ? "Поиск" : "Найти книгу"
                color: win.ink
                placeholderTextColor: win.muted
                font.pixelSize: 14
                leftPadding: 36
                rightPadding: 34
                background: Rectangle {
                    radius: 10
                    color: win.paper
                    border.color: search.activeFocus ? win.green : win.line
                }
                Glyph {
                    name: "search"
                    ink: win.muted
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                }
                ActionButton {
                    anchors.right: parent.right
                    glyph: "close"
                    hint: "Очистить"
                    visible: search.text.length > 0
                    onClicked: search.clear()
                }
                onAccepted: if (home.results.length)
                    home.api.open(home.results[0].url)
                Keys.onEscapePressed: {
                    clear();
                    home.forceActiveFocus();
                }
            }
            ActionButton {
                objectName: "updatesButton"
                enabled: !home.api.busy
                glyph: "update"
                hint: win.updates.version ? "Доступно обновление" : "Проверить обновления"
                onClicked: win.showUpdates()
                Rectangle {
                    visible: !!win.updates.version
                    width: 8
                    height: 8
                    radius: 4
                    color: win.green
                    anchors.right: parent.right
                    anchors.top: parent.top
                }
            }
            ActionButton {
                id: themeButton
                objectName: "themeButton"
                glyph: win.reader.theme === 2 ? "system" : win.night ? "moon" : "sun"
                hint: "Тема приложения"
                onClicked: themeMenu.open()
                Popup {
                    id: themeMenu
                    x: parent.width - width
                    y: parent.height + 6
                    padding: 6
                    background: Rectangle {
                        color: win.paper
                        radius: 12
                        border.color: win.line
                    }
                    Column {
                        Repeater {
                            model: win.themes
                            ActionButton {
                                required property int index
                                required property string modelData
                                width: 130
                                objectName: "theme" + index
                                text: modelData
                                glyph: ["sun", "moon", "system"][index]
                                selected: win.reader.theme === index
                                onClicked: {
                                    win.reader.theme = index;
                                    themeMenu.close();
                                }
                            }
                        }
                    }
                }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(184, Math.max(140, home.height * .245))
            radius: 20
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop {
                    position: 0
                    color: win.night ? "#203d39" : "#e4f5ee"
                }
                GradientStop {
                    position: 1
                    color: win.night ? "#254f48" : "#c3ebe2"
                }
            }
            border.color: drop.containsDrag ? win.green : "transparent"
            border.width: 2
            LibraryPattern {
                compact: home.compact
                dragging: drop.containsDrag
                night: win.night
            }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                x: home.compact ? 22 : 34
                spacing: home.compact ? 15 : 20
                Text {
                    text: home.api.busy ? "Открываем книгу…" : drop.containsDrag ? "Отпустите файл" : "Перетащите файл DjVu сюда"
                    font.pixelSize: home.compact ? 16 : home.width < 820 ? 20 : 24
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0
                    color: win.night ? win.ink : "#143f39"
                }
                Row {
                    spacing: 14
                    ActionButton {
                        primary: true
                        glyph: "folder"
                        text: "Открыть файл"
                        enabled: !home.api.busy
                        onClicked: win.choose()
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: Qt.platform.os === "osx" ? "⌘ O" : "Ctrl + O"
                        font.pixelSize: 13
                        color: win.night ? win.muted : "#476d66"
                    }
                }
            }
        }
        Text {
            visible: text.length > 0
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: home.api.error
            color: win.night ? "#ffafa3" : "#ac3b2b"
        }
        RowLayout {
            Layout.topMargin: 6
            spacing: 10
            Text {
                text: search.text.trim() ? "Результаты поиска" : "Недавние"
                color: win.ink
                font.pixelSize: 19
                font.weight: Font.DemiBold
            }
            Text {
                text: home.results.length
                visible: home.books.length > 0
                color: win.muted
                font.pixelSize: 15
            }
        }
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 4
            model: home.results
            ScrollBar.vertical: ScrollBar {}
            Column {
                visible: !list.count
                anchors.horizontalCenter: parent.horizontalCenter
                y: Math.min(56, list.height * .15)
                spacing: 12
                Glyph {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 36
                    height: 36
                    name: home.books.length ? "search" : "book"
                    ink: win.muted
                }
                Text {
                    color: win.muted
                    font.pixelSize: 14
                    text: home.books.length ? "Книг с таким названием нет" : "Здесь появятся книги, которые вы открывали"
                }
            }
            delegate: ItemDelegate {
                id: entry
                required property var modelData
                required property int index
                objectName: "recent" + index
                readonly property real progress: (modelData.page + 1) / modelData.total
                width: list.width
                height: 88
                padding: 0
                hoverEnabled: true
                Accessible.name: modelData.title
                onClicked: home.api.open(modelData.url)
                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }
                background: Rectangle {
                    color: entry.hovered || entry.visualFocus ? win.soft : win.paper
                    radius: 12
                    border.color: entry.visualFocus ? win.green : "transparent"
                }
                contentItem: RowLayout {
                    spacing: home.compact ? 10 : 18
                    Image {
                        Layout.leftMargin: 16
                        source: entry.modelData.cover
                        Layout.preferredWidth: 44
                        Layout.preferredHeight: 62
                        fillMode: Image.PreserveAspectFit
                        Rectangle {
                            anchors.fill: parent
                            color: "transparent"
                            border.color: "#22000000"
                            radius: 2
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Text {
                            Layout.fillWidth: true
                            text: entry.modelData.title
                            textFormat: Text.PlainText
                            font.pixelSize: 15
                            font.weight: Font.DemiBold
                            color: win.ink
                            elide: Text.ElideMiddle
                        }
                        Text {
                            text: "Страница " + (entry.modelData.page + 1) + " из " + entry.modelData.total
                            color: win.muted
                            font.pixelSize: 13
                        }
                    }
                    Rectangle {
                        visible: !home.compact
                        Layout.preferredWidth: 132
                        Layout.preferredHeight: 5
                        radius: 3
                        color: win.line
                        Rectangle {
                            width: Math.max(4, parent.width * entry.progress)
                            height: 5
                            radius: 3
                            color: win.green
                        }
                    }
                    Text {
                        Layout.preferredWidth: 44
                        horizontalAlignment: Text.AlignRight
                        text: Math.round(entry.progress * 100) + "%"
                        color: win.green
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }
                    ActionButton {
                        Layout.rightMargin: 12
                        glyph: "close"
                        ink: win.muted
                        hint: "Убрать из истории"
                        onClicked: home.api.forget(entry.modelData.path)
                    }
                }
            }
        }
    }
}
