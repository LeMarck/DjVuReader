import QtQuick
import QtQuick.Controls

Item {
    id: tabs
    objectName: "bookTabs"
    required property bool separate
    readonly property var books: win.reader.tabs
    readonly property int current: win.reader.activeTab
    readonly property int capacity: Math.max(2, Math.floor((width - 76) / 160))
    readonly property int shown: Math.min(books.length, capacity)
    readonly property bool overflow: books.length > capacity
    readonly property real tabWidth: Math.max(0, Math.min(232, (width - (overflow ? 76 : 38)) / Math.max(1, shown) - 4))
    readonly property bool menuVisible: menu.visible
    // Keep visible tabs fixed when another document replaces the Viewer.
    readonly property int first: Math.max(0, current - shown + 1, Math.min(win.firstVisibleTab, current, books.length - shown))
    visible: books.length > 1
    enabled: !win.reader.busy && !win.blocked
    implicitHeight: 38

    function rememberStart() {
        if (width > 0 && current >= 0)
            win.firstVisibleTab = first;
    }
    onFirstChanged: Qt.callLater(rememberStart)
    function closeMenu() {
        menu.close();
    }
    function choose(index) {
        // Closing the popup releases its delegates. Capture the index first.
        closeMenu();
        win.selectTab(index);
    }
    onOverflowChanged: if (!overflow)
        closeMenu()

    component BookButton: Button {
        id: bookButton
        required property int position
        readonly property var entry: tabs.books[position]
        readonly property bool selected: position === tabs.current
        readonly property color ink: selected ? win.kit.accent : win.kit.muted
        readonly property string privacy: entry?.privateBook ? qsTranslate("Reader", "Без записи в историю") : ""
        text: entry?.title || ""
        Accessible.name: text + (privacy ? " · " + privacy : "")
        Accessible.description: (position + 1) + " / " + tabs.books.length
        Accessible.selected: selected
        focusPolicy: Qt.TabFocus
        hoverEnabled: true
        ToolTip.visible: hovered
        ToolTip.text: (entry?.path || text) + (privacy ? "\n" + privacy : "")
        ToolTip.delay: win.kit.tooltipDelay
        leftPadding: 9
        rightPadding: 3
        HoverHandler {
            cursorShape: Qt.PointingHandCursor
        }
        contentItem: Item {
            Glyph {
                id: lock
                visible: !!bookButton.privacy
                name: "lock"
                ink: bookButton.ink
                width: 16
                height: 16
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                anchors.fill: parent
                anchors.leftMargin: lock.visible ? 21 : 0
                verticalAlignment: Text.AlignVCenter
                text: bookButton.text
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
                color: bookButton.ink
                font.pixelSize: 13
                font.weight: bookButton.selected ? Font.DemiBold : Font.Normal
            }
        }
        background: Rectangle {
            radius: win.kit.buttonRadius
            color: "transparent"
            border.color: bookButton.visualFocus ? win.kit.accent : "transparent"
        }
        onClicked: tabs.choose(position)
    }

    Row {
        spacing: 4
        Repeater {
            model: tabs.shown
            Rectangle {
                id: tab
                required property int index
                width: tabs.tabWidth
                height: tabs.height
                radius: win.kit.buttonRadius
                color: nameButton.selected ? (tabs.separate ? win.kit.paper : win.kit.tint) : nameButton.hovered || closeButton.hovered ? win.kit.line : "transparent"
                BookButton {
                    id: nameButton
                    objectName: "bookTab" + position
                    position: tabs.first + tab.index
                    Accessible.role: Accessible.PageTab
                    anchors.left: parent.left
                    anchors.right: closeButton.left
                    height: parent.height
                }
                ActionButton {
                    id: closeButton
                    objectName: "closeTab" + nameButton.position
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.right: parent.right
                    anchors.rightMargin: 3
                    width: 30
                    height: 30
                    focusPolicy: Qt.TabFocus
                    glyph: "close"
                    ink: hovered ? win.kit.accent : nameButton.ink
                    hint: qsTranslate("Reader", "Закрыть вкладку")
                    Accessible.name: hint + " · " + nameButton.text
                    onClicked: win.closeTab(nameButton.position)
                }
                Rectangle {
                    visible: tabs.separate && nameButton.selected
                    color: win.kit.accent
                    height: 2
                    anchors.bottom: parent.bottom
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.margins: 8
                    anchors.bottomMargin: 0
                }
            }
        }
        ActionButton {
            objectName: "newTabButton"
            anchors.verticalCenter: parent.verticalCenter
            glyph: "plus"
            hint: qsTranslate("Reader", "Новая вкладка")
            onClicked: win.leave()
        }
        ActionButton {
            id: allTabs
            objectName: "allTabsButton"
            visible: tabs.overflow
            anchors.verticalCenter: parent.verticalCenter
            glyph: "speed"
            hint: qsTranslate("Reader", "Все вкладки")
            onClicked: menu.open()
            Popup {
                id: menu
                width: Math.min(360, tabs.width)
                height: Math.min(40 * tabs.books.length + 12, win.height * .7)
                x: allTabs.width - width
                y: allTabs.height + 5
                padding: 6
                focus: true
                modal: true
                dim: false
                onOpened: {
                    list.currentIndex = tabs.current;
                    list.positionViewAtIndex(list.currentIndex, ListView.Contain);
                    list.forceActiveFocus();
                }
                background: Rectangle {
                    color: win.kit.paper
                    border.color: win.kit.line
                    radius: 12
                }
                contentItem: ListView {
                    id: list
                    objectName: "allTabsList"
                    clip: true
                    model: menu.visible ? tabs.books.length : 0
                    ScrollBar.vertical: ScrollBar {}
                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Home || event.key === Qt.Key_End) {
                            currentIndex = event.key === Qt.Key_Home ? 0 : count - 1;
                            positionViewAtIndex(currentIndex, ListView.Contain);
                            event.accepted = true;
                        }
                    }
                    Keys.onReturnPressed: tabs.choose(currentIndex)
                    Keys.onEnterPressed: tabs.choose(currentIndex)
                    delegate: BookButton {
                        id: listed
                        required property int index
                        objectName: "listedTab" + index
                        position: index
                        width: list.width - 10
                        height: 40
                        highlighted: ListView.isCurrentItem
                        background: Rectangle {
                            color: listed.highlighted ? win.kit.tint : listed.hovered ? win.kit.soft : "transparent"
                            radius: win.kit.buttonRadius
                        }
                    }
                }
            }
        }
    }
}
