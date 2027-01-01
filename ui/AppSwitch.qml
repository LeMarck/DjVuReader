import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Switch {
    id: toggle
    implicitWidth: Math.max(implicitIndicatorWidth, implicitContentWidth) + leftPadding + rightPadding
    leftPadding: 0
    rightPadding: 0
    font.pixelSize: 14
    contentItem: Text {
        text: toggle.text
        font: toggle.font
        color: win.kit.ink
        rightPadding: text ? toggle.indicator.width + 10 : 0
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.WordWrap
    }
    indicator: Rectangle {
        implicitWidth: 36
        implicitHeight: 21
        radius: 11
        x: toggle.width - width - toggle.rightPadding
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
