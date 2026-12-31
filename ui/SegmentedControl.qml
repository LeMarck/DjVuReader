import QtQuick
import QtQuick.Layouts

Rectangle {
    id: choices
    required property var labels
    required property int current
    property bool vertical: false
    signal chosen(int choice)
    Layout.fillWidth: true
    implicitHeight: vertical ? labels.length * (win.kit.compactHeight + 2) + 4 : win.kit.buttonHeight
    radius: 11
    color: win.kit.soft
    GridLayout {
        anchors.fill: parent
        anchors.margins: 3
        columns: choices.vertical ? 1 : choices.labels.length
        columnSpacing: 2
        rowSpacing: 2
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
}
