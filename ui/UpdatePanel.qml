import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

AppPopup {
    id: panel
    objectName: "updatePanel"
    readonly property var api: win.updates
    readonly property bool newer: !!api.version
    anchors.centerIn: Overlay.overlay
    width: Math.min(460, win.width - 32)
    closePolicy: api.transferring ? Popup.NoAutoClose : Popup.CloseOnEscape | Popup.CloseOnPressOutside
    padding: 22
    contentItem: ColumnLayout {
        spacing: 14
        RowLayout {
            Layout.fillWidth: true
            Rectangle {
                implicitWidth: 40
                implicitHeight: 40
                radius: 12
                color: win.kit.tint
                Glyph {
                    name: "update"
                    ink: win.kit.accent
                    anchors.centerIn: parent
                }
            }
            ColumnLayout {
                Layout.leftMargin: 6
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: qsTranslate("Reader", "Обновления")
                    color: win.kit.ink
                    font.pixelSize: 21
                    font.bold: true
                }
                Text {
                    text: "DjVu Reader " + Qt.application.version
                    color: win.kit.muted
                    font.pixelSize: 13
                }
            }
            Item {
                Layout.fillWidth: true
            }
            ActionButton {
                objectName: "cancelDownload"
                visible: panel.api.transferring && !panel.api.installing
                text: qsTranslate("Reader", "Прервать")
                ink: win.kit.accent
                onClicked: panel.api.cancel()
            }
            ActionButton {
                objectName: "refreshUpdates"
                visible: panel.newer && !panel.api.transferring
                enabled: !panel.api.busy
                glyph: "refresh"
                hint: qsTranslate("Reader", "Проверить ещё раз")
                onClicked: panel.api.check()
            }
            ActionButton {
                objectName: "closeUpdates"
                visible: !panel.api.transferring
                glyph: "close"
                hint: qsTranslate("Reader", "Закрыть")
                onClicked: panel.close()
            }
        }
        Text {
            objectName: "updateStatus"
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: win.kit.ink
            font.pixelSize: 15
            font.weight: Font.DemiBold
            text: panel.api.transferring ? transfer.label : panel.api.busy ? qsTranslate("Reader", "Проверяем обновления…") : panel.newer ? qsTranslate("Reader", "Доступна версия ") + panel.api.version + (panel.api.error ? "\n" + panel.api.error : "") : panel.api.error || qsTranslate("Reader", "Установлена последняя версия")
        }
        Flickable {
            id: scroll
            objectName: "releaseNotes"
            Layout.fillWidth: true
            visible: panel.newer && !panel.api.transferring && !!panel.api.notes
            Layout.preferredHeight: Math.min(contentHeight, Math.max(58, win.height - 420), 180)
            clip: true
            contentWidth: width
            contentHeight: changes.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            onVisibleChanged: if (visible)
                contentY = 0
            ScrollBar.vertical: ScrollBar {
                objectName: "notesScrollBar"
                policy: scroll.contentHeight > scroll.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
            }
            Column {
                id: changes
                readonly property string notes: win.reader.english && panel.api.englishNotes ? panel.api.englishNotes : panel.api.notes
                onNotesChanged: scroll.contentY = 0
                width: scroll.width - 16
                spacing: 9
                Repeater {
                    // Keep release text plain, even if a remote entry contains markup.
                    model: {
                        const lines = changes.notes.trim().split(/\n+/);
                        // Bound the number of delegates while keeping the entire text.
                        if (lines.length > 200)
                            lines.push(lines.splice(199).join("\n"));
                        return lines;
                    }
                    delegate: Row {
                        objectName: "noteEntry"
                        required property string modelData
                        readonly property bool bullet: /^\s*[-*•]\s+/.test(modelData)
                        width: changes.width
                        spacing: 8
                        Text {
                            visible: parent.bullet
                            text: "•"
                            color: win.kit.accent
                            font.pixelSize: 15
                        }
                        Text {
                            width: parent.width - (parent.bullet ? 16 : 0)
                            text: parent.modelData.replace(/^\s*[-*•]\s+/, "")
                            textFormat: Text.PlainText
                            wrapMode: Text.Wrap
                            color: win.kit.ink
                            font.pixelSize: 14
                        }
                    }
                }
            }
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            visible: panel.newer
            text: (panel.api.transferring || panel.api.canInstall) ? qsTranslate("Reader", "После проверки пакета приложение перезапустится. Система может запросить подтверждение.") : panel.api.direct ? qsTranslate("Reader", "Автоустановка недоступна для этой копии. Можно скачать пакет в браузере.") : qsTranslate("Reader", "Подходящий пакет не найден. Выберите сборку на странице выпуска.")
            color: win.kit.muted
            font.pixelSize: 13
        }
        UpdateProgress {
            id: transfer
            Layout.fillWidth: true
            visible: panel.api.transferring
            phase: panel.api.phase
            downloaded: panel.api.progress
        }
        ActionButton {
            visible: panel.api.canInstall && !panel.api.transferring && !panel.api.busy
            text: qsTranslate("Reader", "Скачать в браузере")
            ink: win.kit.accent
            onClicked: if (panel.api.download())
                panel.close()
        }
        RowLayout {
            visible: !panel.api.transferring
            Layout.alignment: Qt.AlignRight
            Layout.topMargin: 4
            spacing: 10
            ActionButton {
                objectName: "updateDismiss"
                secondary: true
                text: panel.newer ? qsTranslate("Reader", "Позже") : qsTranslate("Reader", "Закрыть")
                onClicked: panel.close()
            }
            ActionButton {
                objectName: "updateAction"
                primary: true
                enabled: !panel.api.busy && !win.reader.busy
                text: panel.api.canInstall ? qsTranslate("Reader", "Скачать и установить") : panel.newer ? (panel.api.direct ? qsTranslate("Reader", "Скачать") : qsTranslate("Reader", "Открыть GitHub")) : qsTranslate("Reader", "Проверить ещё раз")
                onClicked: {
                    if (!panel.newer)
                        panel.api.check();
                    else if (panel.api.canInstall)
                        panel.api.install(win.night, win.reader.english);
                    else if (panel.api.download())
                        panel.close();
                }
            }
        }
    }
}
