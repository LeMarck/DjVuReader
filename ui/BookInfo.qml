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
    height: Math.min(viewer.height - 48, rows.implicitHeight + titleRow.height + 56)
    padding: 20
    modal: true
    focus: true
    background: Rectangle {
        radius: 16
        color: win.paper
        border.color: win.line
    }
    onAboutToShow: {
        index = viewer.page;
        details = null;
        win.reader.inspect(index);
    }
    Connections {
        target: win.reader
        function onInspected(page, values) {
            if (page === info.index)
                info.details = values;
        }
    }
    component Field: Column {
        required property string label
        required property string value
        width: parent.width
        spacing: 3
        Text {
            width: parent.width
            text: parent.label
            textFormat: Text.PlainText
            color: win.muted
            font.pixelSize: 13
            wrapMode: Text.Wrap
        }
        Text {
            width: parent.width
            text: parent.value
            textFormat: Text.PlainText
            color: win.ink
            font.pixelSize: 15
            wrapMode: Text.Wrap
        }
    }
    RowLayout {
        id: titleRow
        width: parent.width
        Text {
            text: "Свойства документа"
            font.pixelSize: 20
            font.bold: true
            color: win.ink
            Layout.fillWidth: true
        }
        ActionButton {
            glyph: "close"
            hint: "Закрыть"
            onClicked: info.close()
        }
    }
    ScrollView {
        id: viewport
        anchors {
            top: titleRow.bottom
            topMargin: 16
            bottom: parent.bottom
            left: parent.left
            right: parent.right
        }
        clip: true
        contentWidth: availableWidth
        Column {
            id: rows
            width: viewport.availableWidth - 12
            spacing: 14
            Field {
                label: "Файл"
                value: info.viewer.book ? info.viewer.book.title : ""
            }
            Field {
                label: "Размер файла и число страниц"
                value: info.details ? info.details.size + "  ·  " + info.viewer.count + " стр." : "…"
            }
            Field {
                label: "Скан · страница " + (info.index + 1)
                value: info.details ? info.details.width + " × " + info.details.height + " пкс  ·  " + info.details.dpi + " dpi" : "…"
            }
            Field {
                label: "Текстовый слой на странице"
                value: info.details ? info.details.text : "…"
            }
            Repeater {
                model: info.details ? Object.keys(info.details.fields) : []
                Field {
                    required property string modelData
                    label: modelData
                    value: info.details ? String(info.details.fields[modelData]) : ""
                }
            }
        }
    }
}
