import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

AppPopup {
    id: panel
    objectName: "updatePanel"
    readonly property var api: win.updates
    readonly property bool newer: !!api.version
    readonly property bool verificationFailed: api.failure === "Verification"
    readonly property bool installationFailed: api.failure === "Installation"
    readonly property bool restartFailed: api.failure === "Restart"
    readonly property bool failed: verificationFailed || installationFailed || restartFailed
    readonly property bool recheck: !newer || verificationFailed || restartFailed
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
                visible: !panel.recheck && !panel.api.transferring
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
            color: panel.failed && !panel.api.busy ? win.kit.warning : win.kit.ink
            font.pixelSize: 15
            font.weight: Font.DemiBold
            text: {
                if (panel.api.transferring)
                    return transfer.label;
                if (panel.api.busy)
                    return qsTranslate("Reader", "Проверяем обновления…");
                if (panel.verificationFailed)
                    return qsTranslate("Reader", "Не удалось проверить пакет");
                if (panel.installationFailed)
                    return qsTranslate("Reader", "Не удалось установить обновление");
                if (panel.restartFailed)
                    return qsTranslate("Reader", "Не удалось подтвердить запуск обновления");
                if (panel.newer)
                    return qsTranslate("Reader", "Доступна версия ") + panel.api.version + (panel.api.error ? "\n" + panel.api.error : "");
                return panel.api.error || qsTranslate("Reader", "Установлена последняя версия");
            }
        }
        Flickable {
            id: scroll
            objectName: "releaseNotes"
            Layout.fillWidth: true
            visible: panel.newer && !panel.failed && !panel.api.transferring && !!panel.api.notes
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
                    delegate: Column {
                        id: entry
                        objectName: "noteEntry"
                        required property string modelData
                        required property int index
                        readonly property bool bullet: /^\s*[-*•]\s+/.test(modelData)
                        readonly property bool heading: modelData.startsWith("## ")
                        width: changes.width
                        spacing: 9
                        Rectangle {
                            width: entry.width
                            height: 1
                            visible: entry.heading && entry.index > 0
                            color: win.kit.line
                        }
                        Row {
                            spacing: 8
                            Text {
                                visible: entry.bullet
                                text: "•"
                                color: win.kit.accent
                                font.pixelSize: 15
                            }
                            Text {
                                width: entry.width - (entry.bullet ? 16 : 0)
                                text: entry.modelData.replace(/^(?:\s*[-*•]\s+|## )/, "")
                                textFormat: Text.PlainText
                                wrapMode: Text.Wrap
                                color: entry.heading ? win.kit.accent : win.kit.ink
                                font.pixelSize: 14
                                font.bold: entry.heading
                            }
                        }
                    }
                }
            }
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            visible: panel.newer && !panel.api.busy
            text: {
                if (panel.restartFailed)
                    return panel.api.rolledBack ? qsTranslate("Reader", "Запуск обновления не удался. Восстановлена предыдущая версия.") : qsTranslate("Reader", "Новое окно не подтвердило запуск. Проверьте установку вручную.");
                if (panel.verificationFailed)
                    return qsTranslate("Reader", "Установка отменена. Для безопасности используйте текущую версию и повторите проверку позже.");
                if (panel.installationFailed)
                    return qsTranslate("Reader", "Скачайте версию %1 в браузере и установите её вручную.").arg(panel.api.version);
                if (panel.api.transferring || panel.api.canInstall)
                    return qsTranslate("Reader", "После проверки пакета приложение перезапустится. Система может запросить подтверждение.");
                return panel.api.direct ? qsTranslate("Reader", "Автоустановка недоступна для этой копии. Можно скачать пакет в браузере.") : qsTranslate("Reader", "Подходящий пакет не найден. Выберите сборку на странице выпуска.");
            }
            color: win.kit.muted
            font.pixelSize: 13
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            visible: panel.failed && !panel.api.busy && !!panel.api.error
            text: panel.api.error
            color: win.kit.warning
            font.pixelSize: 13
        }
        UpdateProgress {
            id: transfer
            Layout.fillWidth: true
            visible: panel.api.transferring
            phase: panel.api.phase
            downloaded: panel.api.progress
        }
        RowLayout {
            visible: !panel.api.transferring
            Layout.alignment: Qt.AlignRight
            Layout.topMargin: 4
            spacing: 10
            ActionButton {
                objectName: "updateDismiss"
                secondary: true
                text: panel.newer && !panel.failed ? qsTranslate("Reader", "Позже") : qsTranslate("Reader", "Закрыть")
                onClicked: panel.close()
            }
            ActionButton {
                objectName: "updateAction"
                primary: true
                enabled: !panel.api.busy && !win.reader.busy
                text: {
                    if (panel.recheck)
                        return qsTranslate("Reader", "Проверить ещё раз");
                    if (panel.installationFailed)
                        return qsTranslate("Reader", "Скачать в браузере");
                    if (panel.api.canInstall)
                        return qsTranslate("Reader", "Скачать и установить");
                    return panel.api.direct ? qsTranslate("Reader", "Скачать") : qsTranslate("Reader", "Открыть GitHub");
                }
                onClicked: {
                    if (panel.recheck)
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
