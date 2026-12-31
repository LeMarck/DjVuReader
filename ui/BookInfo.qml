import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: info
    objectName: "bookInfo"
    required property var viewer
    property int index: 0
    property var details: null
    anchors.centerIn: parent
    width: Math.min(440, viewer.width - 32)
    height: Math.min(viewer.height - 48, rows.implicitHeight + titleRow.height + controls.height + 18)
    padding: 0
    modal: true
    focus: true
    background: Rectangle {
        radius: 18
        color: win.paper
        border.color: win.line
    }
    onAboutToShow: {
        index = viewer.page;
        details = null;
        content.contentY = 0;
        win.reader.inspect(index);
    }
    Connections {
        target: win.reader
        function onInspected(page, values) {
            if (page === info.index)
                info.details = values;
        }
    }
    readonly property var fields: details ? Object.keys(details.fields) : []
    component Value: TextEdit {
        readOnly: true
        textFormat: TextEdit.PlainText
        selectByMouse: true
        wrapMode: TextEdit.Wrap
        color: win.ink
        font.pixelSize: 14
        selectedTextColor: win.paper
        selectionColor: win.green
        activeFocusOnTab: true
        onActiveFocusChanged: {
            if (activeFocus) {
                const top = mapToItem(content.contentItem, 0, 0).y;
                if (top < content.contentY || top + height > content.contentY + content.height)
                    content.scrollTo(top);
            }
        }
        Keys.onPressed: event => content.navigate(event)
    }
    component Field: Item {
        id: field
        required property string label
        required property string value
        width: parent.width
        implicitHeight: Math.max(caption.implicitHeight, valueText.contentHeight)
        Text {
            id: caption
            width: field.width * .37
            text: field.label
            textFormat: Text.PlainText
            color: win.muted
            font.pixelSize: 14
            wrapMode: Text.Wrap
        }
        Value {
            id: valueText
            objectName: "propertyValue_" + field.label
            x: caption.width + 10
            width: field.width - x
            text: field.value
            horizontalAlignment: TextEdit.AlignRight
        }
    }
    component Heading: Column {
        required property string title
        width: parent.width
        spacing: 15
        Rectangle {
            width: parent.width
            height: 1
            color: win.line
        }
        Text {
            text: parent.title
            color: win.green
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
    }
    DialogHeader {
        id: titleRow
        height: 74
        title: "Свойства документа"
        onDismissed: info.close()
    }
    Flickable {
        id: content
        objectName: "propertyScroll"
        focus: true
        function scrollTo(y) {
            contentY = Math.max(0, Math.min(contentHeight - height, y));
        }
        function navigate(event) {
            if (event.modifiers !== Qt.NoModifier)
                return;
            switch (event.key) {
            case Qt.Key_PageUp:
                scrollTo(contentY - height);
                break;
            case Qt.Key_PageDown:
                scrollTo(contentY + height);
                break;
            case Qt.Key_Home:
                scrollTo(0);
                break;
            case Qt.Key_End:
                scrollTo(contentHeight);
                break;
            default:
                return;
            }
            event.accepted = true;
        }
        Keys.onPressed: event => navigate(event)
        anchors {
            top: titleRow.bottom
            bottom: controls.top
            left: parent.left
            right: parent.right
        }
        clip: true
        contentWidth: width
        contentHeight: rows.implicitHeight + 18
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        Column {
            id: rows
            x: 22
            width: content.width - 44
            spacing: 14
            topPadding: 18
            RowLayout {
                width: parent.width
                spacing: 13
                Rectangle {
                    Layout.preferredWidth: 42
                    Layout.preferredHeight: 46
                    radius: 10
                    color: win.tint
                    Glyph {
                        anchors.centerIn: parent
                        name: "file"
                        ink: win.green
                        width: 24
                        height: 24
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    spacing: 5
                    Value {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        text: info.viewer.book ? info.viewer.book.title || "" : ""
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                    }
                    Value {
                        readonly property int n: info.viewer.count
                        readonly property string unit: n % 100 >= 11 && n % 100 <= 14 ? "страниц" : n % 10 === 1 ? "страница" : n % 10 >= 2 && n % 10 <= 4 ? "страницы" : "страниц"
                        text: info.details ? info.details.size + "  ·  " + n + " " + unit : "…"
                        font.pixelSize: 13
                        color: win.muted
                    }
                }
            }
            Heading {
                title: "О книге"
                visible: info.fields.length > 0
            }
            Repeater {
                model: info.fields
                Field {
                    required property string modelData
                    label: ({
                            "title": "Название",
                            "author": "Автор",
                            "subject": "Тема",
                            "year": "Год",
                            "publisher": "Издательство"
                        })[modelData.toLowerCase()] || modelData
                    value: info.details ? String(info.details.fields[modelData]) : ""
                }
            }
            Heading {
                title: "Страница " + (info.index + 1)
            }
            Field {
                label: "Размер скана"
                value: info.details ? info.details.width + " × " + info.details.height + " пкс" : "…"
            }
            Field {
                label: "Разрешение"
                value: info.details ? info.details.dpi + " dpi" : "…"
            }
            Field {
                label: "Текстовый слой"
                value: info.details ? info.details.text : "…"
            }
        }
    }
    Rectangle {
        id: controls
        anchors.bottom: parent.bottom
        width: parent.width
        height: 56
        color: "transparent"
        Rectangle {
            width: parent.width
            height: 1
            color: win.line
        }
        ActionButton {
            anchors.left: parent.left
            anchors.leftMargin: 15
            anchors.verticalCenter: parent.verticalCenter
            glyph: "folder"
            text: win.commands.revealTitle
            ink: win.green
            onClicked: win.commands.reveal(win.reader.book.path)
        }
        ActionButton {
            objectName: "copyPath"
            anchors.right: parent.right
            anchors.rightMargin: 15
            anchors.verticalCenter: parent.verticalCenter
            glyph: "copy"
            text: feedback.running ? "Скопировано" : "Скопировать путь"
            onClicked: {
                win.reader.copyPath();
                feedback.restart();
            }
            Timer {
                id: feedback
                interval: 1500
            }
        }
    }
}
