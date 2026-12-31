import QtQuick

Item {
    id: header
    required property string title
    signal dismissed
    implicitHeight: 60
    width: parent.width
    clip: true
    Rectangle {
        width: parent.width
        height: parent.height + 18
        radius: 18
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop {
                position: 0
                color: win.night ? "#143b38" : "#e1f6ef"
            }
            GradientStop {
                position: 1
                color: win.night ? "#0f5049" : "#b9eee4"
            }
        }
        LibraryPattern {
            compact: true
            dragging: false
            night: win.night
            headerMode: true
        }
    }
    Text {
        x: 22
        width: parent.width - 80
        anchors.verticalCenter: parent.verticalCenter
        text: header.title
        elide: Text.ElideRight
        font.pixelSize: 20
        font.bold: true
        color: win.ink
    }
    ActionButton {
        id: closeButton
        objectName: "dialogClose"
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        background: Rectangle {
            radius: 8
            color: win.paper
            opacity: closeButton.hovered ? 1 : .65
            border.color: closeButton.visualFocus ? win.green : "transparent"
        }
        glyph: "close"
        hint: "Закрыть"
        onClicked: header.dismissed()
    }
}
