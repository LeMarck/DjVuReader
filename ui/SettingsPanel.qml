import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

AppPopup {
    id: panel
    objectName: "settingsPanel"
    width: Math.min(win.width < 500 ? 360 : 460, win.width - 28)
    height: Math.min(win.height - 28, header.height + options.implicitHeight + 44)
    readonly property bool compact: width < 380
    contentItem: Item {
        Accessible.name: header.title
    }
    component Caption: Text {
        font.pixelSize: 14
        font.weight: Font.DemiBold
        color: win.kit.ink
    }
    DialogHeader {
        id: header
        title: qsTranslate("Reader", "Настройки")
        onDismissed: panel.close()
    }
    Flickable {
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        width: parent.width
        clip: true
        contentHeight: options.implicitHeight + 44
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        ColumnLayout {
            id: options
            y: 22
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width - (panel.compact ? 32 : 44)
            spacing: 8
            Caption {
                text: qsTranslate("Reader", "Язык интерфейса")
            }
            SegmentedControl {
                objectName: "languageOptions"
                labels: [qsTranslate("Reader", "Системный"), "Русский", "English"]
                current: win.reader.language
                onChosen: choice => win.reader.language = choice
            }
            Caption {
                Layout.topMargin: 11
                text: qsTranslate("Reader", "Тема приложения")
            }
            SegmentedControl {
                labels: [win.themes[2], win.themes[0], win.themes[1]]
                current: (win.reader.theme + 1) % 3
                onChosen: choice => win.reader.theme = (choice + 2) % 3
            }
            Caption {
                Layout.topMargin: 11
                text: qsTranslate("Reader", "При запуске")
            }
            SegmentedControl {
                vertical: panel.compact
                labels: [qsTranslate("Reader", "Продолжить чтение"), qsTranslate("Reader", "Открыть библиотеку")]
                current: win.reader.startInLibrary ? 1 : 0
                onChosen: choice => win.reader.startInLibrary = choice === 1
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.topMargin: 14
                Layout.bottomMargin: 10
                implicitHeight: 1
                color: win.kit.line
            }
            RowLayout {
                Layout.fillWidth: true
                Column {
                    Layout.fillWidth: true
                    spacing: 3
                    Caption {
                        text: "DjVu Reader"
                    }
                    Text {
                        text: Qt.application.version
                        font.pixelSize: 13
                        color: win.kit.muted
                    }
                }
                ActionButton {
                    id: checkButton
                    objectName: "settingsUpdates"
                    text: qsTranslate("Reader", "Проверить обновления")
                    ink: win.kit.accent
                    implicitHeight: win.kit.buttonHeight
                    Layout.preferredWidth: implicitWidth + 16
                    background: Rectangle {
                        radius: win.kit.buttonRadius
                        color: checkButton.hovered ? win.kit.soft : win.kit.tint
                        border.color: checkButton.visualFocus ? win.kit.accent : "transparent"
                    }
                    onClicked: {
                        panel.close();
                        win.checkUpdates(true);
                    }
                }
            }
        }
    }
}
