import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

AppPopup {
    id: info
    objectName: "bookInfo"
    required property var viewer
    property int index: 0
    property var details: null
    function pageCount(n: int): string {
        if (win.reader.english)
            return n + " " + (n === 1 ? qsTranslate("Reader", "страница") : qsTranslate("Reader", "страниц"));
        if (n % 100 < 11 || n % 100 > 14) {
            if (n % 10 === 1)
                return n + " " + qsTranslate("Reader", "страница");
            if (n % 10 >= 2 && n % 10 <= 4)
                return n + " " + qsTranslate("Reader", "страницы");
        }
        return n + " " + qsTranslate("Reader", "страниц");
    }
    width: Math.min(440, viewer.width - 32)
    height: Math.min(viewer.height - 48, rows.implicitHeight + titleRow.height + controls.height + 18)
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
        color: win.kit.ink
        font.pixelSize: 14
        selectedTextColor: win.kit.paper
        selectionColor: win.kit.accent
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
            color: win.kit.muted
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
            color: win.kit.line
        }
        Text {
            text: parent.title
            color: win.kit.accent
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
    }
    DialogHeader {
        id: titleRow
        height: 74
        title: qsTranslate("Reader", "Свойства документа")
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
                    color: win.kit.tint
                    Glyph {
                        anchors.centerIn: parent
                        name: "file"
                        ink: win.kit.accent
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
                        text: info.details ? info.details.size + "  ·  " + info.pageCount(info.viewer.count) : "…"
                        font.pixelSize: 13
                        color: win.kit.muted
                    }
                }
            }
            Heading {
                title: qsTranslate("Reader", "О книге")
                visible: info.fields.length > 0
            }
            Repeater {
                model: info.fields
                Field {
                    required property string modelData
                    label: ({
                            "title": qsTranslate("Reader", "Название"),
                            "author": qsTranslate("Reader", "Автор"),
                            "subject": qsTranslate("Reader", "Тема"),
                            "year": qsTranslate("Reader", "Год"),
                            "publisher": qsTranslate("Reader", "Издательство")
                        })[modelData.toLowerCase()] || modelData
                    value: info.details ? String(info.details.fields[modelData]) : ""
                }
            }
            Heading {
                title: qsTranslate("Reader", "Страница ") + (info.index + 1)
            }
            Field {
                label: qsTranslate("Reader", "Размер скана")
                value: info.details ? info.details.width + " × " + info.details.height + qsTranslate("Reader", " пкс") : "…"
            }
            Field {
                label: qsTranslate("Reader", "Разрешение")
                value: info.details ? info.details.dpi + " dpi" : "…"
            }
            Field {
                label: qsTranslate("Reader", "Текстовый слой")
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
            color: win.kit.line
        }
        ActionButton {
            anchors.left: parent.left
            anchors.leftMargin: 15
            anchors.verticalCenter: parent.verticalCenter
            glyph: "folder"
            text: win.commands.revealTitle
            ink: win.kit.accent
            onClicked: win.commands.reveal(win.reader.book.path)
        }
        ActionButton {
            objectName: "copyPath"
            anchors.right: parent.right
            anchors.rightMargin: 15
            anchors.verticalCenter: parent.verticalCenter
            glyph: "copy"
            text: feedback.running ? qsTranslate("Reader", "Скопировано") : qsTranslate("Reader", "Скопировать путь")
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
