import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: panel
    objectName: "updatePanel"
    readonly property var api: win.updates
    readonly property bool newer: !!api.version
    anchors.centerIn: Overlay.overlay
    width: Math.min(460,win.width-32)
    modal: true
    closePolicy: api.transferring ? Popup.NoAutoClose : Popup.CloseOnEscape | Popup.CloseOnPressOutside
    focus: true
    padding: 22
    background: Rectangle { color: win.paper; radius: 18; border.color: win.line }
    contentItem: ColumnLayout {
        spacing: 14
        RowLayout {
            Layout.fillWidth: true
            Rectangle {
                implicitWidth: 40; implicitHeight: 40; radius: 12; color: win.tint
                Glyph { name: "update"; ink: win.green; anchors.centerIn: parent }
            }
            ColumnLayout {
                Layout.leftMargin: 6
                Layout.fillWidth: true
                spacing: 2
                Text { text: "Обновления"; color: win.ink; font.pixelSize: 21; font.bold: true }
                Text { text: "DjVu Reader "+Qt.application.version; color: win.muted; font.pixelSize: 13 }
            }
            Item { Layout.fillWidth: true }
            ActionButton {
                objectName: "refreshUpdates"
                visible: panel.newer && !panel.api.transferring
                enabled: !panel.api.busy
                glyph: "refresh"; hint: "Проверить ещё раз"
                onClicked: panel.api.check()
            }
            ActionButton { objectName: "closeUpdates"; visible: !panel.api.transferring; glyph: "close"; hint: "Закрыть"; onClicked: panel.close() }
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: win.ink; font.pixelSize: 15; font.weight: Font.DemiBold
            text: panel.api.installing ? "Устанавливаем обновление…"
                  : panel.api.transferring ? "Загрузка обновления · "+panel.api.progress+" %"
                  : panel.api.busy ? "Проверяем обновления…"
                  : panel.api.error || (panel.newer ? "Доступна версия "+panel.api.version
                                                     : "Установлена последняя версия")
        }
        ScrollView {
            id: scroll
            Layout.fillWidth: true
            visible: panel.newer && !panel.api.transferring && !!panel.api.notes
            Layout.preferredHeight: Math.min(changes.implicitHeight,Math.max(58,win.height-420),180)
            clip: true
            contentWidth: availableWidth
            Text {
                id: changes
                width: scroll.availableWidth-14
                text: panel.api.notes
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                color: win.ink; font.pixelSize: 14
            }
        }
        Text {
            Layout.fillWidth: true; wrapMode: Text.Wrap
            visible: panel.newer
            text: panel.api.canInstall ? "После проверки пакета приложение перезапустится. Система может запросить подтверждение."
                  : panel.api.direct ? "Автоустановка недоступна для этой копии. Можно скачать пакет в браузере."
                                     : "Подходящий пакет не найден. Выберите сборку на странице выпуска."
            color: win.muted; font.pixelSize: 13
        }
        ProgressBar {
            Layout.fillWidth: true
            visible: panel.api.transferring
            indeterminate: panel.api.installing
            value: panel.api.progress / 100
        }
        ActionButton {
            visible: panel.api.canInstall && !panel.api.transferring && !panel.api.busy
            text: "Скачать в браузере"
            ink: win.green
            onClicked: if(panel.api.download()) panel.close()
        }
        Rectangle { Layout.fillWidth: true; height: 1; color: win.line }
        Switch {
            id: startup
            objectName: "autoUpdates"
            Layout.fillWidth: true
            implicitHeight: 36
            padding: 0
            visible: !panel.api.transferring
            text: "Проверять на GitHub при запуске"
            checked: panel.api.automatic
            onToggled: panel.api.automatic=checked
            contentItem: Text {
                text: startup.text; color: win.ink; font.pixelSize: 14
                verticalAlignment: Text.AlignVCenter
                rightPadding: 56
            }
            indicator: Rectangle {
                implicitWidth: 42; implicitHeight: 24; radius: 12
                x: startup.width-width
                y: (startup.height-height)/2
                color: startup.checked ? (win.sepia?win.green:"#087968") : win.night?"#566568":"#b3c0c3"
                border.color: startup.visualFocus ? win.ink : "transparent"
                border.width: 2
                Behavior on color { ColorAnimation { duration: 120 } }
                Rectangle {
                    width: 18; height: 18; radius: 9; color: "white"
                    y: 3; x: 3+startup.visualPosition*(parent.width-width-6)
                    Behavior on x { enabled: !startup.down; NumberAnimation { duration: 120 } }
                }
            }
            HoverHandler { cursorShape: Qt.PointingHandCursor }
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            Layout.topMargin: 4
            spacing: 10
            ActionButton {
                objectName: "updateDismiss"
                secondary: true
                visible: !panel.api.installing
                text: panel.api.transferring ? "Отменить" : panel.newer?"Позже":"Закрыть"
                onClicked: panel.api.transferring ? panel.api.cancel() : panel.close()
            }
            ActionButton {
                objectName: "updateAction"
                primary: true
                visible: !panel.api.transferring
                enabled: !panel.api.busy && !win.reader.busy
                text: panel.api.canInstall ? "Скачать и установить" : panel.newer ? (panel.api.direct?"Скачать":"Открыть GitHub") : "Проверить ещё раз"
                onClicked: {
                    if(!panel.newer) panel.api.check()
                    else if(panel.api.canInstall) panel.api.install()
                    else if(panel.api.download()) panel.close()
                }
            }
        }
    }
}
