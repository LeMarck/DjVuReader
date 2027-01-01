import QtQuick
import QtQuick.Layouts

Rectangle {
    id: notice
    required property string message
    property string buttonName: ""
    readonly property bool passive: !buttonName
    property real availableWidth: parent.width
    property string actionText: ""
    readonly property bool warning: !passive && !actionText
    signal triggered
    width: Math.min(availableWidth - 32, row.implicitWidth + (passive ? 34 : 32))
    height: Math.max(50, row.implicitHeight + 18)
    color: win.kit.notice
    border.color: win.kit.noticeBorder
    radius: 14
    Accessible.role: Accessible.AlertMessage
    Accessible.name: message
    MouseArea {
        anchors.fill: parent
        enabled: !notice.passive
        acceptedButtons: Qt.AllButtons
    }
    RowLayout {
        id: row
        x: 17
        width: parent.width - (notice.passive ? 34 : 29)
        anchors.verticalCenter: parent.verticalCenter
        spacing: 12
        Glyph {
            visible: notice.warning
            name: "warning"
            ink: "#ffaf98"
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            spacing: 3
            Text {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: notice.message.split("\n")[0]
                textFormat: Text.PlainText
                maximumLineCount: 2
                wrapMode: Text.Wrap
                elide: Text.ElideMiddle
                color: "white"
                font.weight: notice.warning ? Font.DemiBold : Font.Medium
                font.pixelSize: 14
            }
            Text {
                visible: text.length > 0
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: notice.message.split("\n").slice(1).join(" ")
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: "#c3d4d3"
                font.pixelSize: 13
            }
        }
        ActionButton {
            id: button
            visible: !notice.passive
            objectName: notice.buttonName
            text: notice.actionText
            hint: notice.warning ? qsTranslate("Reader", "Закрыть") : ""
            glyph: notice.warning ? "close" : "undo"
            ink: notice.warning ? "#e3edeb" : "#7aebd2"
            background: Rectangle {
                radius: 8
                color: button.hovered || button.visualFocus ? "#456061" : "transparent"
            }
            onClicked: notice.triggered()
        }
    }
}
