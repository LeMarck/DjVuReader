import QtQuick
import QtQuick.Controls

Button {
    id: control
    property bool primary: false
    property string hint: ""
    implicitHeight: 40
    implicitWidth: Math.max(40,contentItem.implicitWidth+(primary?42:16))
    hoverEnabled: true
    ToolTip.visible: hovered && hint.length>0
    ToolTip.text: hint
    ToolTip.delay: 450
    Accessible.name: hint || text
    contentItem: Text {
        text: control.text
        font.pixelSize: control.text.length===1 ? 21 : 15
        font.weight: Font.Medium
        color: control.primary ? "white" : win.ink
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: 11
        color: control.primary ? (control.hovered?"#13564c":"#197565") :
               control.hovered || control.down ? win.tint : "transparent"
        opacity: control.enabled ? (control.down?.7:1) : .45
        border.color: control.visualFocus ? win.green : "transparent"
    }
}
