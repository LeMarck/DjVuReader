import QtQuick
import QtQuick.Layouts

RowLayout {
    id: header
    required property string title
    required property string closeName
    property string titleName: ""
    signal dismissed
    Layout.leftMargin: 18
    Layout.rightMargin: 16
    Layout.preferredHeight: win.kit.headerHeight
    Text {
        objectName: header.titleName
        Layout.fillWidth: true
        text: header.title
        font.bold: true
        font.pixelSize: 21
        color: win.kit.ink
    }
    ActionButton {
        objectName: header.closeName
        glyph: "close"
        hint: qsTranslate("Reader", "Закрыть")
        onClicked: header.dismissed()
    }
}
