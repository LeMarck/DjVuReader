import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: search
    required property var panel
    readonly property string stateName: win.reader.searchState
    readonly property bool noText: stateName === "noText"
    readonly property int selection: Math.max(0, panel.matchIndex)
    property int pendingStep: 0
    Layout.fillWidth: true
    Layout.fillHeight: true
    Layout.leftMargin: 16
    Layout.rightMargin: 16
    spacing: 8

    Connections {
        target: search.panel
        function onAboutToHide() {
            search.pendingStep = 0;
        }
        function onTabChanged() {
            search.pendingStep = 0;
        }
        function onOpened() {
            if (search.panel.searchActive && !query.activeFocus)
                search.focusQuery();
        }
    }
    onStateNameChanged: {
        // The results model and search state share a notification.
        if (stateName === "ready" && pendingStep)
            Qt.callLater(applyPendingStep);
        else
            pendingStep = 0;
    }
    function applyPendingStep() {
        if (pendingStep && stateName === "ready" && panel.visible && panel.searchActive) {
            const direction = pendingStep;
            pendingStep = 0;
            step(direction);
        }
    }

    function focusQuery() {
        if (noText) {
            showPages.forceActiveFocus();
            return;
        }
        query.forceActiveFocus();
        query.selectAll();
    }
    function submit() {
        pendingStep = 0;
        panel.matchIndex = -1;
        win.reader.search(query.text, caseOption.checked, wordOption.checked);
    }
    function pick(index) {
        panel.viewer.visitMatch(index);
        panel.finishVisit();
    }
    function step(direction) {
        if (stateName === "searching" && query.activeFocus) {
            pendingStep = direction;
            return;
        }
        pendingStep = 0;
        const n = results.count;
        if (n > 0) {
            const restoreFocus = panel.keepOpenAfterVisit && query.activeFocus;
            const start = panel.matchIndex < 0 && direction < 0 ? 0 : panel.matchIndex;
            pick((start + direction + n) % n);
            if (restoreFocus)
                query.forceActiveFocus();
        }
    }
    // Snippets come from untrusted documents.
    function escaped(value) {
        return value.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
    }

    Rectangle {
        visible: !search.noText
        Layout.fillWidth: true
        Layout.preferredHeight: 40
        radius: 10
        color: win.kit.soft
        border.color: query.activeFocus ? win.kit.accent : win.kit.line
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 4
            Glyph {
                name: "search"
                ink: win.kit.muted
            }
            TextField {
                id: query
                objectName: "searchField"
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                placeholderText: qsTranslate("Reader", "Найти в книге")
                Accessible.name: placeholderText
                placeholderTextColor: win.kit.muted
                color: win.kit.ink
                background: null
                selectByMouse: true
                onTextEdited: search.submit()
                Keys.onPressed: event => {
                    if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter) && !inputMethodComposing) {
                        search.step(event.modifiers & Qt.ShiftModifier ? -1 : 1);
                        event.accepted = true;
                    }
                }
            }
            ActionButton {
                objectName: "clearSearch"
                glyph: "close"
                hint: qsTranslate("Reader", "Очистить поиск")
                visible: query.text.length > 0
                onClicked: {
                    query.clear();
                    search.submit();
                    query.forceActiveFocus();
                }
            }
        }
    }
    component SearchOption: CheckBox {
        id: option
        padding: 2
        spacing: 6
        indicator: Rectangle {
            x: option.leftPadding
            y: (option.height - height) / 2
            implicitWidth: 16
            implicitHeight: 16
            radius: 4
            border.color: option.visualFocus || option.hovered ? win.kit.accent : win.kit.muted
            color: option.checked ? win.kit.primary : win.kit.paper
            Text {
                anchors.centerIn: parent
                text: "✓"
                visible: option.checked
                color: "white"
                font.bold: true
            }
        }
        contentItem: Text {
            text: option.text
            color: win.kit.ink
            font: option.font
            leftPadding: option.indicator.width + option.spacing
            verticalAlignment: Text.AlignVCenter
            wrapMode: Text.Wrap
        }
    }
    RowLayout {
        visible: !search.noText
        Layout.fillWidth: true
        SearchOption {
            id: caseOption
            objectName: "matchCase"
            text: qsTranslate("Reader", "Учитывать регистр")
            font.pixelSize: 13
            onToggled: search.submit()
        }
        SearchOption {
            id: wordOption
            objectName: "wholeWords"
            text: qsTranslate("Reader", "Слово целиком")
            font.pixelSize: 13
            onToggled: search.submit()
        }
    }
    ColumnLayout {
        visible: !results.count
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.topMargin: 42
        spacing: 12
        Text {
            objectName: "searchStatus"
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            color: win.kit.ink
            font.bold: search.noText
            text: {
                switch (search.stateName) {
                case "noText":
                    return qsTranslate("Reader", "В книге нет текстового слоя");
                case "error":
                    return qsTranslate("Reader", "Не удалось выполнить поиск");
                case "searching":
                    return qsTranslate("Reader", "Поиск…");
                case "ready":
                    return qsTranslate("Reader", "Ничего не найдено");
                default:
                    return qsTranslate("Reader", "Введите слово или фразу");
                }
            }
        }
        Text {
            visible: search.noText
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            color: win.kit.muted
            text: qsTranslate("Reader", "Поиск по тексту недоступен. Найдите нужную страницу по миниатюрам.")
        }
        ActionButton {
            id: showPages
            visible: search.noText
            objectName: "showThumbnails"
            Layout.alignment: Qt.AlignHCenter
            text: qsTranslate("Reader", "Показать миниатюры")
            secondary: true
            ink: win.kit.accent
            onClicked: search.panel.tab = 1
        }
        Item {
            Layout.fillHeight: true
        }
    }
    Rectangle {
        visible: results.count > 0
        Layout.fillWidth: true
        Layout.preferredHeight: 1
        color: win.kit.line
    }
    RowLayout {
        visible: results.count > 0
        Text {
            objectName: "matchCount"
            Layout.fillWidth: true
            color: win.kit.muted
            text: qsTranslate("Reader", "%1 из %2").arg(search.selection + 1).arg(results.count + (win.reader.matchesLimited ? "+" : ""))
        }
        ActionButton {
            objectName: "previousMatch"
            glyph: "previous"
            rotation: 90
            hint: qsTranslate("Reader", "Предыдущее совпадение")
            onClicked: search.step(-1)
        }
        ActionButton {
            objectName: "nextMatch"
            glyph: "next"
            rotation: 90
            hint: qsTranslate("Reader", "Следующее совпадение")
            onClicked: search.step(1)
        }
    }
    ListView {
        id: results
        objectName: "searchResults"
        visible: count > 0
        Layout.fillHeight: true
        Layout.fillWidth: true
        clip: true
        spacing: 3
        ScrollBar.vertical: ScrollBar {}
        model: win.reader.matches
        currentIndex: count ? search.selection : -1
        delegate: ItemDelegate {
            id: hit
            required property int index
            required property var modelData
            objectName: "match" + index
            width: ListView.view.width
            padding: 12
            hoverEnabled: true
            Accessible.name: heading.text + " " + modelData.before + modelData.text + modelData.after
            background: Rectangle {
                radius: 9
                color: hit.ListView.isCurrentItem ? win.kit.tint : hit.hovered ? win.kit.soft : "transparent"
                border.color: hit.visualFocus ? win.kit.accent : "transparent"
            }
            contentItem: ColumnLayout {
                Text {
                    id: heading
                    Layout.fillWidth: true
                    text: qsTranslate("Reader", "Страница %1").arg(search.panel.viewer.pageLabel(hit.modelData.page))
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    color: win.kit.accent
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    textFormat: Text.RichText
                    color: win.kit.ink
                    text: search.escaped(hit.modelData.before) + '<span style="background-color:#fbc650;color:#19292c">' + search.escaped(hit.modelData.text) + '</span>' + search.escaped(hit.modelData.after)
                }
            }
            onClicked: search.pick(index)
        }
    }
}
