import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Switch {
    id: toggle
    font.pixelSize: 13
    indicator: Rectangle {
        implicitWidth: 36
        implicitHeight: 21
        radius: 11
        x: toggle.leftPadding
        y: (toggle.height - height) / 2
        color: toggle.checked ? win.kit.accent : win.kit.line
        Rectangle {
            width: 17
            height: 17
            radius: 9
            y: 2
            color: "white"
            x: 2 + 15 * toggle.visualPosition
            Behavior on x {
                NumberAnimation {
                    duration: 100
                }
            }
        }
    }
    Layout.fillWidth: true
}
