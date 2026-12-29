import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Drawer {
    id: panel
    objectName: "readingPanel"
    required property var viewer
    edge: Qt.RightEdge
    width: Math.min(viewer.width, 368)
    dim: false
    height: viewer.height
    background: Rectangle {
        color: win.paper
        border.color: win.line
    }
    palette.text: win.ink
    palette.windowText: win.ink
    palette.highlight: win.green
    palette.button: win.tint

    component Toggle: Switch {
        id: toggle
        font.pixelSize: 13
        indicator: Rectangle {
            implicitWidth: 36
            implicitHeight: 21
            radius: 11
            x: toggle.leftPadding
            y: (toggle.height - height) / 2
            color: toggle.checked ? win.green : win.line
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
    component Caption: Text {
        color: win.muted
        font.pixelSize: 14
        font.weight: Font.Medium
        Layout.topMargin: 6
    }
    component Choices: RowLayout {
        id: choices
        required property var labels
        required property int current
        signal chosen(int choice)
        Layout.fillWidth: true
        spacing: 2
        Layout.preferredHeight: 40
        Item {
            Layout.preferredWidth: 0
            Layout.fillHeight: true
            Rectangle {
                x: -1
                width: choices.width
                height: 40
                radius: 11
                color: win.soft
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
                selected: choices.current === index
                text: modelData
                onClicked: choices.chosen(index)
            }
        }
    }
    component Adjustment: ColumnLayout {
        id: adjustment
        required property string label
        required property int amount
        required property int low
        required property int high
        property string unit: "%"
        signal edited(int amount)
        spacing: 0
        RowLayout {
            Caption {
                text: adjustment.label
                Layout.fillWidth: true
            }
            Caption {
                text: Math.round(slider.valueAt(slider.position)) + " " + adjustment.unit
                color: win.green
            }
        }
        Slider {
            id: slider
            Layout.fillWidth: true
            objectName: "slider" + adjustment.label
            Accessible.name: adjustment.label
            implicitHeight: 32
            background: Rectangle {
                x: slider.leftPadding
                y: (slider.height - height) / 2
                width: slider.availableWidth
                height: 4
                radius: 2
                color: win.line
                Rectangle {
                    width: parent.width * slider.visualPosition
                    height: 4
                    radius: 2
                    color: win.green
                }
            }
            handle: Rectangle {
                x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
                y: (slider.height - height) / 2
                width: 16
                height: 16
                radius: 8
                color: win.paper
                border.color: win.green
                border.width: slider.pressed ? 4 : 2
            }
            from: adjustment.low
            to: adjustment.high
            stepSize: 1
            value: adjustment.amount
            live: false
            onMoved: if (!pressed)
                adjustment.edited(Math.round(value))
            onPressedChanged: if (!pressed)
                adjustment.edited(Math.round(valueAt(position)))
        }
    }
    ScrollView {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        ColumnLayout {
            x: 16
            width: parent.width - 32
            spacing: 5
            RowLayout {
                Layout.topMargin: 10
                Text {
                    text: "Чтение"
                    color: win.ink
                    font.pixelSize: 22
                    font.bold: true
                    Layout.fillWidth: true
                }
                ActionButton {
                    glyph: "close"
                    hint: "Закрыть"
                    onClicked: panel.close()
                }
            }
            Caption {
                text: "Страницы"
            }
            Choices {
                labels: ["Лента", "Страница", "Разворот"]
                current: viewer.mode
                onChosen: i => viewer.configure(i, viewer.turns, 1)
            }
            RowLayout {
                Toggle {
                    objectName: "trimToggle"
                    text: "Убрать поля"
                    checked: viewer.trim
                    onToggled: viewer.trim = checked
                }
                ActionButton {
                    glyph: "left"
                    hint: "Влево на 90°"
                    onClicked: viewer.configure(viewer.mode, viewer.turns - 1, viewer.zoom)
                }
                Text {
                    text: viewer.turns * 90 + "°"
                    color: win.ink
                }
                ActionButton {
                    glyph: "right"
                    hint: "Вправо на 90°"
                    onClicked: viewer.configure(viewer.mode, viewer.turns + 1, viewer.zoom)
                }
            }
            Caption {
                text: "Тема приложения"
            }
            Choices {
                labels: win.themes
                current: win.reader.theme
                onChosen: i => win.reader.theme = i
            }
            Adjustment {
                label: "Яркость"
                amount: viewer.brightness
                low: -50
                high: 50
                onEdited: n => viewer.brightness = n
            }
            Adjustment {
                label: "Контраст"
                amount: viewer.contrast
                low: -75
                high: 100
                onEdited: n => viewer.contrast = n
            }
            ActionButton {
                Layout.fillWidth: true
                Layout.bottomMargin: 12
                text: "Сбросить настройки книги"
                onClicked: {
                    viewer.configure(0, 0, 1);
                    viewer.trim = false;
                    viewer.brightness = viewer.contrast = 0;
                    viewer.speed = 40;
                    viewer.loupe = viewer.playing = false;
                }
            }
        }
    }
}
