import QtQuick
import QtQuick.Controls

Popup {
    anchors.centerIn: parent
    padding: 0
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    background: Rectangle {
        radius: win.kit.dialogRadius
        color: win.kit.paper
        border.color: win.kit.line
    }
}
