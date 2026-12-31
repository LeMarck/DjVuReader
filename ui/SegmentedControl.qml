import QtQuick
import QtQuick.Layouts

RowLayout {
    id: choices
    required property var labels
    required property int current
    signal chosen(int choice)
    Layout.fillWidth: true
    spacing: 2
    Layout.preferredHeight: win.kit.buttonHeight
    Item {
        Layout.preferredWidth: 0
        Layout.fillHeight: true
        Rectangle {
            x: -1
            width: choices.width
            height: win.kit.buttonHeight
            radius: 11
            color: win.kit.soft
            anchors.verticalCenter: parent.verticalCenter
        }
    }
    Repeater {
        model: choices.labels
        ActionButton {
            required property int index
            required property string modelData
            objectName: "choice" + modelData
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.preferredWidth: 1
            selected: choices.current === index
            Accessible.role: Accessible.RadioButton
            Accessible.checkable: true
            Accessible.checked: selected
            text: modelData
            onClicked: choices.chosen(index)
        }
    }
}
