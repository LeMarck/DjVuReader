import QtQuick
import QtQuick.Controls

ActionButton {
    readonly property bool menuVisible: themeMenu.visible
    function closeMenu() {
        themeMenu.close();
    }
    objectName: "themeButton"
    glyph: win.reader.theme === 2 ? "system" : win.night ? "moon" : "sun"
    hint: qsTranslate("Reader", "Тема приложения")
    onClicked: themeMenu.open()
    Popup {
        id: themeMenu
        x: parent.width - width
        y: parent.height + 6
        padding: 6
        background: Rectangle {
            color: win.kit.paper
            radius: 12
            border.color: win.kit.line
        }
        Column {
            Repeater {
                model: win.themes
                ActionButton {
                    required property int index
                    required property string modelData
                    width: 130
                    objectName: "theme" + index
                    text: modelData
                    glyph: ["sun", "moon", "system"][index]
                    selected: win.reader.theme === index
                    onClicked: {
                        win.reader.theme = index;
                        themeMenu.close();
                    }
                }
            }
        }
    }
}
