import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

SidePanel {
    id: toc
    objectName: "drawer"
    readonly property var entries: viewer.book ? viewer.book.outline : []
    property int currentSection: -1
    property var collapsed: ({})
    interactive: entries.length > 0
    width: Math.min(viewer.width * .9, 390)

    // Keep source indices stable when branches are folded.
    function rebuild() {
        let visibleRows = [];
        let hiddenBelow = -1;
        for (let i = 0; i < entries.length; ++i) {
            let item = entries[i];
            if (hiddenBelow >= 0 && item.depth > hiddenBelow)
                continue;
            hiddenBelow = collapsed[i] ? item.depth : -1;
            visibleRows.push({
                sourceIndex: i,
                title: item.title,
                page: item.page,
                depth: item.depth,
                branch: i + 1 < entries.length && entries[i + 1].depth > item.depth,
                folded: !!collapsed[i]
            });
        }
        list.model = visibleRows;
    }
    function toggle(index) {
        const y = list.contentY - list.originY;
        collapsed[index] = !collapsed[index];
        rebuild();
        list.forceLayout();
        list.contentY = list.originY + Math.max(0, Math.min(y, list.contentHeight - list.height));
    }
    function reveal(page) {
        let best = -1;
        for (let i = 0; i < entries.length; ++i) {
            if (entries[i].page <= page && (best < 0 || entries[i].page >= entries[best].page))
                best = i;
        }
        currentSection = best;
        if (best >= 0) {
            delete collapsed[best];
            let depth = entries[best].depth;
            for (let i = best - 1; i >= 0 && depth > 0; --i) {
                if (entries[i].depth < depth) {
                    delete collapsed[i];
                    depth = entries[i].depth;
                }
            }
        }
        rebuild();
        list.forceLayout();
        if (best < 0)
            list.positionViewAtBeginning();
        else
            list.positionViewAtIndex(list.model.findIndex(row => row.sourceIndex === best), ListView.Center);
    }
    onAboutToShow: reveal(viewer.page)
    contentItem: ColumnLayout {
        spacing: 0
        PanelHeader {
            title: qsTranslate("Reader", "Содержание")
            titleName: "contentsTitle"
            closeName: "closeContents"
            onDismissed: toc.close()
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: win.kit.line
        }
        ListView {
            id: list
            objectName: "chapterList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            clip: true
            ScrollBar.vertical: ScrollBar {}
            delegate: ItemDelegate {
                id: chapter
                required property var modelData
                objectName: "chapter" + modelData.sourceIndex
                readonly property bool current: modelData.sourceIndex === toc.currentSection
                width: ListView.view.width
                height: Math.max(44, implicitHeight)
                leftPadding: 12 + Math.min(5, modelData.depth) * 18 + (!modelData.branch && modelData.depth > 0 ? 31 : 0)
                rightPadding: 14
                verticalPadding: 6
                hoverEnabled: true
                Accessible.name: modelData.title + qsTranslate("Reader", ", страница ") + (modelData.page + 1)
                contentItem: RowLayout {
                    ActionButton {
                        visible: chapter.modelData.branch
                        objectName: "fold" + chapter.modelData.sourceIndex
                        Layout.preferredWidth: 26
                        Layout.preferredHeight: 28
                        glyph: "next"
                        rotation: chapter.modelData.folded ? 0 : 90
                        hint: chapter.modelData.folded ? qsTranslate("Reader", "Раскрыть") : qsTranslate("Reader", "Свернуть раздел")
                        onClicked: toc.toggle(chapter.modelData.sourceIndex)
                    }
                    Text {
                        Layout.fillWidth: true
                        text: chapter.modelData.title
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        font.pixelSize: 15
                        font.weight: chapter.current ? Font.Bold : chapter.modelData.branch ? Font.DemiBold : Font.Normal
                        color: chapter.current ? win.kit.accent : win.kit.ink
                    }
                    Text {
                        text: chapter.modelData.page + 1
                        color: win.kit.accent
                        font.bold: chapter.current
                    }
                }
                background: Rectangle {
                    radius: 9
                    color: chapter.current ? win.kit.tint : chapter.hovered ? win.kit.soft : win.kit.paper
                }
                onClicked: {
                    toc.viewer.jump(modelData.page);
                    toc.close();
                }
            }
        }
    }
}
