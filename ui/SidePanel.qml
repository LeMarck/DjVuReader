import QtQuick
import QtQuick.Controls

Drawer {
    required property var viewer
    height: viewer.height
    padding: 0
    dim: false
    background: Rectangle {
        color: win.kit.paper
        border.color: win.kit.line
    }
}
