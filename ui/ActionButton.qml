import QtQuick
import QtQuick.Controls

Button {
    id: control
    property bool primary: false
    property bool secondary: false
    property bool selected: false
    property string glyph: ""
    property string hint: ""
    property color ink: primary ? "white" : selected ? win.kit.accent : win.kit.ink
    implicitHeight: primary || secondary ? win.kit.buttonHeight : win.kit.compactHeight
    implicitWidth: Math.max(win.kit.compactHeight, contentItem.implicitWidth + (primary || secondary ? 32 : 14))
    hoverEnabled: true
    padding: 0
    ToolTip.visible: hovered && hint.length > 0
    ToolTip.text: hint
    ToolTip.delay: win.kit.tooltipDelay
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
        radius: win.kit.buttonRadius
        color: control.primary ? (control.hovered ? win.kit.primaryHover : win.kit.primary) : control.secondary ? (control.hovered || control.down ? win.kit.line : win.kit.soft) : control.selected ? win.kit.paper : control.hovered || control.down ? win.kit.soft : "transparent"
        border.color: control.visualFocus ? win.kit.accent : control.selected ? win.kit.line : "transparent"
        Behavior on color {
            ColorAnimation {
                duration: 110
            }
        }
    }
}
