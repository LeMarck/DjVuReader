import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

AppPopup {
    id: panel
    objectName: "settingsPanel"
    width: Math.min(win.width < 500 ? 408 : 460, win.width - 28)
    height: Math.min(win.height - 28, header.height + options.implicitHeight + 44)
    readonly property bool compact: width < 430
    property bool privacy: false
    property bool confirming: false
    property bool cleared: false
    property bool clearFailed: false
    onClosed: {
        privacy = false;
        confirming = false;
        cleared = false;
        clearFailed = false;
        scroll.contentY = 0;
    }
    function cancelClear() {
        confirming = false;
        clearButton.forceActiveFocus();
    }
    contentItem: Item {
        Accessible.name: header.title
        Keys.onEscapePressed: {
            if (panel.confirming)
                panel.cancelClear();
            else
                panel.close();
        }
    }
    component Caption: Text {
        font.pixelSize: 14
        font.weight: Font.DemiBold
        color: win.kit.ink
    }
    component BodyText: Text {
        Layout.fillWidth: true
        Layout.minimumWidth: 0
        font.pixelSize: 14
        color: win.kit.ink
        wrapMode: Text.Wrap
        lineHeight: 1.25
    }
    component DangerButton: ActionButton {
        id: danger
        ink: win.kit.warning
        implicitHeight: win.kit.buttonHeight
        Layout.preferredWidth: implicitWidth + 12
        background: Rectangle {
            radius: win.kit.buttonRadius
            color: win.night ? "#502e2d" : "#ffedeb"
            border.color: danger.visualFocus || danger.hovered ? danger.ink : "transparent"
        }
    }
    component Divider: Rectangle {
        Layout.fillWidth: true
        implicitHeight: 1
        color: win.kit.line
    }
    DialogHeader {
        id: header
        title: panel.confirming ? qsTranslate("Reader", "Очистить историю?") : qsTranslate("Reader", "Настройки")
        onDismissed: panel.confirming ? panel.cancelClear() : panel.close()
    }
    Flickable {
        id: scroll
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
            spacing: panel.compact ? 12 : 18
            SegmentedControl {
                objectName: "settingsTabs"
                visible: !panel.confirming
                labels: [qsTranslate("Reader", "Основные"), qsTranslate("Reader", "Приватность и история")]
                current: panel.privacy ? 1 : 0
                onChosen: choice => {
                    panel.privacy = choice === 1;
                    scroll.contentY = 0;
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                visible: !panel.privacy
                spacing: panel.compact ? 6 : 8
                Caption {
                    text: qsTranslate("Reader", "Язык интерфейса")
                }
                SegmentedControl {
                    objectName: "languageOptions"
                    labels: [qsTranslate("Reader", "Системный"), "Русский", "English"]
                    current: win.reader.language
                    onChosen: choice => {
                        // Retranslating the labels recreates the focused button.
                        panel.contentItem.forceActiveFocus();
                        win.reader.language = choice;
                    }
                }
                Caption {
                    Layout.topMargin: panel.compact ? 5 : 11
                    text: qsTranslate("Reader", "Тема приложения")
                }
                SegmentedControl {
                    labels: [win.themes[2], win.themes[0], win.themes[1]]
                    current: (win.reader.theme + 1) % 3
                    onChosen: choice => win.reader.theme = (choice + 2) % 3
                }
                Caption {
                    Layout.topMargin: panel.compact ? 5 : 11
                    text: qsTranslate("Reader", "При запуске")
                }
                SegmentedControl {
                    vertical: panel.compact
                    labels: [qsTranslate("Reader", "Продолжить чтение"), qsTranslate("Reader", "Открыть библиотеку")]
                    current: win.reader.startInLibrary ? 1 : 0
                    onChosen: choice => win.reader.startInLibrary = choice === 1
                }
            }
            ColumnLayout {
                visible: panel.privacy && !panel.confirming
                Layout.fillWidth: true
                spacing: 18
                RowLayout {
                    visible: Qt.platform.os === "osx" || Qt.platform.os === "windows"
                    Layout.fillWidth: true
                    spacing: 14
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        BodyText {
                            id: systemLabel
                            text: Qt.platform.os === "windows" ? qsTranslate("Reader", "Показывать недавние книги на панели задач") : qsTranslate("Reader", "Показывать недавние книги в Dock")
                            font.weight: Font.DemiBold
                        }
                        BodyText {
                            font.pixelSize: 13
                            color: win.kit.muted
                            text: Qt.platform.os === "windows" ? qsTranslate("Reader", "Чтобы увидеть список, нажмите правой кнопкой мыши на значок DjVu Reader.") : qsTranslate("Reader", "Список в библиотеке не изменится.")
                        }
                    }
                    AppSwitch {
                        objectName: "systemRecentSwitch"
                        Layout.fillWidth: false
                        padding: 0
                        Accessible.name: systemLabel.text
                        checked: win.reader.systemRecentEnabled
                        onToggled: win.reader.systemRecentEnabled = checked
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 9
                    Glyph {
                        name: "lock"
                        ink: win.kit.accent
                        Layout.alignment: Qt.AlignTop
                        Layout.preferredWidth: 18
                        Layout.preferredHeight: 18
                    }
                    BodyText {
                        font.pixelSize: 13
                        color: win.kit.muted
                        text: qsTranslate("Reader", "Чтобы открыть книгу без сохранения прогресса, выберите «Файл → Открыть без записи в историю…».")
                    }
                }
                Divider {}
                BodyText {
                    visible: panel.clearFailed
                    color: win.kit.warning
                    text: qsTranslate("Reader", "Не удалось полностью очистить историю.")
                }
                DangerButton {
                    id: clearButton
                    objectName: "clearHistory"
                    text: panel.cleared && !win.reader.hasHistory ? qsTranslate("Reader", "История очищена") : qsTranslate("Reader", "Очистить историю")
                    enabled: win.reader.hasHistory && !win.reader.busy
                    onClicked: {
                        panel.confirming = true;
                        cancelButton.forceActiveFocus();
                    }
                }
            }
            ColumnLayout {
                visible: panel.confirming
                Layout.fillWidth: true
                spacing: 12
                BodyText {
                    text: qsTranslate("Reader", "Список «Недавние» будет очищен. Обложки, позиции чтения и настройки книг будут удалены.")
                }
                BodyText {
                    text: qsTranslate("Reader", "Файлы книг останутся на диске.")
                }
                Divider {
                    Layout.topMargin: 6
                    Layout.bottomMargin: 4
                }
                RowLayout {
                    Layout.alignment: Qt.AlignRight
                    spacing: 8
                    ActionButton {
                        id: cancelButton
                        objectName: "cancelClearHistory"
                        text: qsTranslate("Reader", "Отмена")
                        implicitHeight: win.kit.buttonHeight
                        Layout.preferredWidth: implicitWidth + 12
                        ink: win.kit.accent
                        background: Rectangle {
                            radius: win.kit.buttonRadius
                            color: cancelButton.hovered ? win.kit.soft : win.kit.tint
                            border.color: cancelButton.visualFocus ? win.kit.accent : "transparent"
                        }
                        onClicked: panel.cancelClear()
                    }
                    DangerButton {
                        objectName: "confirmClearHistory"
                        text: qsTranslate("Reader", "Очистить")
                        enabled: win.reader.hasHistory && !win.reader.busy
                        onClicked: {
                            panel.cleared = win.reader.clearHistory();
                            panel.clearFailed = !panel.cleared;
                            panel.confirming = false;
                        }
                    }
                }
            }
        }
    }
}
