import QtQuick
import QtQuick.Controls

Button {
    id: control
    property bool primary: false
    property bool secondary: false
    property bool selected: false
    property string glyph: ""
    property string hint: ""
    property color ink: primary ? "white" : selected ? win.green : win.ink
    implicitHeight: primary || secondary ? 40 : 34
    implicitWidth: Math.max(34, contentItem.implicitWidth + (primary || secondary ? 32 : 14))
    hoverEnabled: true
    padding: 0
    ToolTip.visible: hovered && hint.length > 0
    ToolTip.text: hint
    ToolTip.delay: 450
    Accessible.name: hint || text
    opacity: enabled ? (down ? .78 : 1) : .4
    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }
    contentItem: Item {
        implicitWidth: row.implicitWidth
        Row {
            id: row
            anchors.centerIn: parent
            spacing: 8
            Glyph {
                visible: name !== ""
                name: control.glyph
                ink: control.ink
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                visible: text !== ""
                text: control.text
                font.pixelSize: control.primary || control.secondary ? 14 : 13
                font.weight: Font.DemiBold
                color: control.ink
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }
    background: Rectangle {
        radius: 9
        color: control.primary ? (control.hovered ? "#06675b" : "#087968") : control.secondary ? (control.hovered || control.down ? win.line : win.soft) : control.selected ? win.paper : control.hovered || control.down ? win.soft : "transparent"
        border.color: control.visualFocus ? win.green : control.selected ? win.line : "transparent"
        Behavior on color {
            ColorAnimation {
                duration: 110
            }
        }
    }
}
