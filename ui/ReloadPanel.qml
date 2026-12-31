import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

AppPopup {
    id: panel
    objectName: "reloadPanel"
    width: Math.min(460, win.width - 28)
    height: header.height + body.implicitHeight + 44
    onClosed: win.reader.dismissFileChange()
    contentItem: Item {
        Accessible.name: header.title
    }
    DialogHeader {
        id: header
        title: qsTranslate("Reader", "Файл изменён")
        onDismissed: panel.close()
    }
    ColumnLayout {
        id: body
        width: parent.width - 44
        x: 22
        y: header.height + 22
        spacing: 10
        Text {
            Layout.fillWidth: true
            color: win.kit.ink
            text: win.reader.book.title || ""
            textFormat: Text.PlainText
            elide: Text.ElideMiddle
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            text: qsTranslate("Reader", "Файл изменился на диске. Перечитать его и продолжить с текущего места?")
            wrapMode: Text.WordWrap
            font.pixelSize: 14
            color: win.kit.ink
        }
        Rectangle {
            Layout.topMargin: 8
            Layout.bottomMargin: 6
            Layout.fillWidth: true
            implicitHeight: 1
            color: win.kit.line
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: 8
            ActionButton {
                objectName: "keepDocument"
                text: qsTranslate("Reader", "Оставить как есть")
                secondary: true
                ink: win.kit.accent
                onClicked: panel.close()
            }
            ActionButton {
                objectName: "reloadDocument"
                text: qsTranslate("Reader", "Перечитать")
                primary: true
                onClicked: {
                    panel.close();
                    win.reader.reload();
                }
            }
        }
    }
}
