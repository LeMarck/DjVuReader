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
    Shortcut {
        sequences: [StandardKey.Paste]
        enabled: !search.activeFocus && !win.blocked && !home.api.busy
        onActivated: home.api.pasteFile()
    }
    readonly property bool compact: width < 680
    Shortcut {
        sequences: [StandardKey.Find]
        enabled: search.visible && !win.blocked
        onActivated: {
            search.forceActiveFocus();
            search.selectAll();
        }
    }
    DropArea {
        id: drop
        enabled: win.commands.available
        anchors.fill: parent
        onEntered: drag => drag.accepted = drag.hasUrls
        onDropped: event => {
            if (event.hasUrls) {
                win.openBooks(event.urls);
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
            ActionButton {
                objectName: "returnToBook"
                visible: home.api.lastTab >= 0
                enabled: win.commands.available
                glyph: "back"
                hint: qsTranslate("Reader", "Вернуться к книге")
                onClicked: win.selectTab(home.api.lastTab)
            }
            Image {
                visible: home.api.lastTab < 0
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                source: "library-mark.svg"
                sourceSize: Qt.size(68, 68)
                mipmap: true
            }
            Text {
                text: qsTranslate("Reader", "Библиотека")
                font.pixelSize: home.compact ? 21 : 26
                font.weight: Font.Bold
                font.letterSpacing: -.25
                color: win.kit.ink
                Layout.fillWidth: true
            }
            TextField {
                id: search
                objectName: "search"
                visible: home.books.length > 0
                Layout.preferredWidth: home.compact ? 134 : 242
                implicitHeight: 36
                placeholderText: home.compact ? qsTranslate("Reader", "Поиск") : qsTranslate("Reader", "Найти книгу")
                color: win.kit.ink
                placeholderTextColor: win.kit.muted
                font.pixelSize: 14
                leftPadding: 36
                rightPadding: 34
                background: Rectangle {
                    radius: 10
                    color: win.kit.paper
                    border.color: search.activeFocus ? win.kit.accent : win.kit.line
                }
                Glyph {
                    name: "search"
                    ink: win.kit.muted
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                }
                ActionButton {
                    anchors.right: parent.right
                    glyph: "close"
                    hint: qsTranslate("Reader", "Очистить")
                    visible: search.text.length > 0
                    onClicked: search.clear()
                }
                onAccepted: if (home.results.length)
                    win.openRecent(home.results[0])
                Keys.onEscapePressed: {
                    clear();
                    home.forceActiveFocus();
                }
            }
            ActionButton {
                objectName: "updatesButton"
                enabled: !home.api.busy
                glyph: "update"
                visible: !!win.updates.version
                hint: qsTranslate("Reader", "Доступно обновление")
                onClicked: win.showUpdates()
                Rectangle {
                    visible: !!win.updates.version
                    width: 8
                    height: 8
                    radius: 4
                    color: win.kit.accent
                    anchors.right: parent.right
                    anchors.top: parent.top
                }
            }
            ThemeButton {}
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
            border.color: drop.containsDrag ? win.kit.accent : "transparent"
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
                    text: home.api.busy ? qsTranslate("Reader", "Открываем книгу…") : drop.containsDrag ? qsTranslate("Reader", "Отпустите файл") : qsTranslate("Reader", "Перетащите файл DjVu сюда")
                    font.pixelSize: home.compact ? 16 : home.width < 820 ? 20 : 24
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0
                    color: win.night ? win.kit.ink : "#143f39"
                }
                Row {
                    spacing: 14
                    ActionButton {
                        objectName: "openFileButton"
                        primary: true
                        glyph: "folder"
                        text: qsTranslate("Reader", "Открыть файл")
                        enabled: !home.api.busy
                        onClicked: win.commands.open.trigger()
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: Qt.platform.os === "osx" ? "⌘ O" : "Ctrl + O"
                        font.pixelSize: 13
                        color: win.night ? win.kit.muted : "#476d66"
                    }
                }
            }
        }
        RowLayout {
            Layout.topMargin: 6
            spacing: 10
            Text {
                text: search.visible && search.text.trim() ? qsTranslate("Reader", "Результаты поиска") : qsTranslate("Reader", "Недавние")
                color: win.kit.ink
                font.pixelSize: 19
                font.weight: Font.DemiBold
            }
            Text {
                text: home.results.length
                visible: home.books.length > 0
                color: win.kit.muted
                font.pixelSize: 15
            }
        }
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            bottomMargin: notices.height
            spacing: 4
            model: home.results
            ScrollBar.vertical: ScrollBar {}
            Column {
                visible: !list.count
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.verticalCenter: parent.verticalCenter
                anchors.verticalCenterOffset: -notices.height / 2
                spacing: 12
                Image {
                    objectName: "libraryCat"
                    visible: !home.books.length && list.height > 70
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: height * 1.6
                    height: Math.max(0, Math.min(104, list.height - notices.height - 52))
                    source: visible ? (win.night ? "cat-dark.svg" : "cat-light.svg") : ""
                }
                Glyph {
                    visible: home.books.length > 0
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 36
                    height: 36
                    name: "search"
                    ink: win.kit.muted
                }
                Text {
                    color: win.kit.muted
                    font.pixelSize: 14
                    text: home.books.length ? qsTranslate("Reader", "Книг с таким названием нет") : qsTranslate("Reader", "Здесь появятся книги, которые вы открывали")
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
                readonly property bool alreadyOpen: home.api.tabs.some(tab => !tab.privateBook && tab.path === modelData.path)
                Accessible.name: alreadyOpen ? modelData.title + ", " + qsTranslate("Reader", "Уже открыта") : modelData.title
                Accessible.description: modelData.missing ? qsTranslate("Reader", "Файл недоступен. Выберите его заново.") : ""
                onClicked: win.openRecent(modelData)
                TapHandler {
                    acceptedButtons: Qt.RightButton
                    onTapped: contextMenu.popup()
                }
                Keys.onMenuPressed: contextMenu.popup()
                Menu {
                    id: contextMenu
                    MenuItem {
                        text: win.commands.revealTitle
                        onTriggered: win.commands.reveal(entry.modelData.path)
                    }
                }
                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }
                background: Rectangle {
                    color: entry.hovered || entry.visualFocus ? win.kit.soft : win.kit.paper
                    radius: 12
                    border.color: entry.visualFocus ? win.kit.accent : "transparent"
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
                            text: (entry.alreadyOpen ? "✓ " : "") + entry.modelData.title
                            textFormat: Text.PlainText
                            font.pixelSize: 15
                            font.weight: Font.DemiBold
                            color: win.kit.ink
                            elide: Text.ElideMiddle
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 5
                            Glyph {
                                visible: entry.modelData.missing
                                name: "warning"
                                ink: win.kit.warning
                                Layout.preferredWidth: 16
                                Layout.preferredHeight: 16
                            }
                            Text {
                                objectName: "recentStatus" + entry.index
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                                text: entry.modelData.missing ? qsTranslate("Reader", "Файл недоступен. Выберите его заново.") : qsTranslate("Reader", "Страница ") + (entry.modelData.page + 1) + qsTranslate("Reader", " из ") + entry.modelData.total
                                color: entry.modelData.missing ? win.kit.warning : win.kit.muted
                                font.pixelSize: 13
                            }
                        }
                    }
                    Rectangle {
                        visible: !home.compact
                        Layout.preferredWidth: 132
                        Layout.preferredHeight: 5
                        radius: 3
                        color: win.kit.line
                        Rectangle {
                            width: Math.max(4, parent.width * entry.progress)
                            height: 5
                            radius: 3
                            color: win.kit.accent
                        }
                    }
                    Text {
                        Layout.preferredWidth: 44
                        horizontalAlignment: Text.AlignRight
                        text: Math.round(entry.progress * 100) + "%"
                        color: win.kit.accent
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }
                    ActionButton {
                        Layout.rightMargin: 12
                        glyph: "close"
                        ink: win.kit.muted
                        objectName: "forget" + entry.index
                        hint: qsTranslate("Reader", "Убрать из истории")
                        onClicked: home.api.forget(entry.modelData.path)
                    }
                }
            }
        }
    }
    Column {
        id: notices
        width: parent.width
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 16
        spacing: 8
        NotificationBar {
            objectName: "openFailure"
            visible: !!home.api.error
            anchors.horizontalCenter: parent.horizontalCenter
            message: home.api.error
            buttonName: "dismissFailure"
            onTriggered: home.api.error = ""
            Timer {
                running: !!home.api.error
                interval: 6000
                onTriggered: home.api.error = ""
            }
        }
        NotificationBar {
            visible: home.api.pendingCount > 0
            anchors.horizontalCenter: parent.horizontalCenter
            message: home.api.pendingCount > 1 ? qsTranslate("Reader", "Удалено из недавних · ") + home.api.pendingCount : qsTranslate("Reader", "Книга удалена из недавних")
            buttonName: "undoForget"
            actionText: qsTranslate("Reader", "Отменить")
            onTriggered: home.api.undoForget()
        }
    }
}
