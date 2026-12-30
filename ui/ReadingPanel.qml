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
    padding: 0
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
    component SectionTitle: Text {
        font.pixelSize: 16
        font.bold: true
        color: win.ink
    }
    component Divider: Rectangle {
        Layout.fillWidth: true
        Layout.topMargin: 8
        Layout.bottomMargin: 5
        Layout.preferredHeight: 1
        color: win.line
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
                Layout.preferredWidth: 1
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
        required property string resetHint
        property int initial: 0
        property bool temperature: false
        readonly property int shown: Math.round(slider.valueAt(slider.position))
        readonly property bool modified: shown !== initial
        signal edited(int amount)
        spacing: 0
        RowLayout {
            Caption {
                text: adjustment.label
                Layout.topMargin: 2
                Layout.fillWidth: true
            }
            AbstractButton {
                id: reset
                objectName: "reset" + adjustment.label
                horizontalPadding: 8
                enabled: adjustment.modified
                hoverEnabled: true
                Accessible.name: adjustment.resetHint
                ToolTip.visible: hovered && enabled
                ToolTip.delay: 450
                ToolTip.text: adjustment.resetHint
                Layout.preferredHeight: 28
                Layout.topMargin: 2
                onClicked: adjustment.edited(adjustment.initial)
                contentItem: RowLayout {
                    spacing: 6
                    Glyph {
                        name: "refresh"
                        transform: Scale {
                            origin.x: 8
                            xScale: -1
                        }
                        ink: win.green
                        visible: adjustment.modified
                        Layout.preferredWidth: 16
                        Layout.preferredHeight: 16
                    }
                    Text {
                        horizontalAlignment: Text.AlignRight
                        font.pixelSize: 13
                        font.weight: Font.Medium
                        color: win.green
                        text: adjustment.initial === 100 ? (adjustment.shown / 100).toFixed(2).replace(".", ",") : (adjustment.shown > 0 ? "+" : "") + adjustment.shown + " %"
                    }
                }
                background: Rectangle {
                    radius: 7
                    color: reset.hovered && reset.enabled ? win.soft : "transparent"
                    border.color: reset.visualFocus ? win.green : "transparent"
                }
            }
        }
        Slider {
            id: slider
            Layout.fillWidth: true
            objectName: "slider" + adjustment.label
            Accessible.name: adjustment.label
            implicitHeight: 28
            background: Rectangle {
                x: slider.leftPadding
                y: (slider.height - height) / 2
                width: slider.availableWidth
                height: 4
                radius: 2
                color: win.line
                Rectangle {
                    anchors.fill: parent
                    visible: adjustment.temperature
                    radius: 2
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop {
                            position: 0
                            color: "#77afd6"
                        }
                        GradientStop {
                            position: .5
                            color: win.line
                        }
                        GradientStop {
                            position: 1
                            color: "#dea259"
                        }
                    }
                }
                Rectangle {
                    visible: !adjustment.temperature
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
    contentItem: ColumnLayout {
        spacing: 0
        RowLayout {
            Layout.leftMargin: 18
            Layout.rightMargin: 16
            Layout.preferredHeight: 60
            Text {
                objectName: "readingTitle"
                Layout.fillWidth: true
                text: "Чтение"
                font.bold: true
                font.pixelSize: 21
                color: win.ink
            }
            ActionButton {
                objectName: "closeReading"
                glyph: "close"
                hint: "Закрыть"
                onClicked: panel.close()
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: win.line
        }
        ScrollView {
            objectName: "readingOptions"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            clip: true
            contentWidth: availableWidth
            ColumnLayout {
                x: 16
                width: parent.width - 32
                spacing: 5
                SectionTitle {
                    Layout.topMargin: 12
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
                Divider {}
                SectionTitle {
                    text: "Изображение"
                }
                Caption {
                    text: "Слой DjVu"
                }
                ComboBox {
                    id: layers
                    objectName: "documentLayer"
                    Accessible.name: "Слой DjVu"
                    Layout.fillWidth: true
                    Layout.preferredHeight: 38
                    model: ["Оригинал", "Чёрно-белый", "Передний план", "Фон"]
                    currentIndex: panel.viewer.documentLayer
                    onActivated: index => panel.viewer.documentLayer = index
                    contentItem: Text {
                        leftPadding: 8
                        text: layers.displayText
                        color: win.ink
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: 14
                    }
                    indicator: Glyph {
                        name: "next"
                        rotation: 90
                        x: layers.width - width - 10
                        y: (layers.height - height) / 2
                    }
                    background: Rectangle {
                        color: win.soft
                        radius: 9
                        border.color: layers.visualFocus ? win.green : win.line
                    }
                    palette.window: win.paper
                    palette.base: win.paper
                    palette.highlight: win.tint
                    palette.highlightedText: win.green
                    palette.buttonText: win.ink
                }
                Text {
                    objectName: "layerHint"
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    color: win.muted
                    font.pixelSize: 12
                    visible: layers.currentIndex > 0
                    text: panel.viewer.layerMissing ? "Выбранный слой виден только на страницах, где он есть. На остальных показан оригинал." : "В этом режиме могут исчезнуть иллюстрации и цветные детали."
                }
                Adjustment {
                    label: "Яркость"
                    resetHint: "Сбросить яркость"
                    amount: viewer.brightness
                    low: -50
                    high: 50
                    onEdited: n => viewer.brightness = n
                }
                Adjustment {
                    label: "Контраст"
                    resetHint: "Сбросить контраст"
                    amount: viewer.contrast
                    low: -75
                    high: 100
                    onEdited: n => viewer.contrast = n
                }
                Adjustment {
                    label: "Гамма"
                    resetHint: "Сбросить гамму"
                    initial: 100
                    low: 50
                    high: 150
                    amount: viewer.gamma
                    onEdited: n => viewer.gamma = n
                }
                Adjustment {
                    label: "Цветовая температура"
                    resetHint: "Сбросить цветовую температуру"
                    temperature: true
                    low: -100
                    high: 100
                    amount: viewer.temperature
                    onEdited: n => viewer.temperature = n
                }
                Divider {}
                ActionButton {
                    objectName: "resetBook"
                    Layout.fillWidth: true
                    Layout.bottomMargin: 12
                    text: "Сбросить настройки книги"
                    onClicked: {
                        viewer.configure(0, 0, 1);
                        viewer.trim = false;
                        viewer.brightness = viewer.contrast = 0;
                        viewer.documentLayer = viewer.temperature = 0;
                        viewer.gamma = 100;
                        viewer.speed = 40;
                        viewer.loupe = viewer.playing = false;
                    }
                }
            }
        }
    }
}
