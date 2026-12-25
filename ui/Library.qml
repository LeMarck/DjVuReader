import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: home
    readonly property var api: win.reader
    readonly property int pad: width<560?16:36
    ColumnLayout {
        width: Math.min(780,parent.width-home.pad*2)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 16
        spacing: 16
        RowLayout {
            spacing: 12
            Rectangle {
                width: 36; height: 36; radius: 11; color: "#197565"
                Row {
                    anchors.centerIn: parent; spacing: 2
                    Repeater {
                        model: 2
                        Rectangle { width: 9; height: 15; radius: 2; rotation: index? -6:6; color: "white" }
                    }
                }
            }
            Text { text: "DjVu Reader"; font.pixelSize: 21; font.bold: true; color: win.ink; Layout.fillWidth: true }
            ActionButton {
                text: win.night?"☀":"☾"
                hint: win.night?"Светлая тема":"Тёмная тема"
                onClicked: home.api.dark=!win.night
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(216,Math.max(124,home.height*.29))
            color: drop.containsDrag?win.tint:win.paper
            border.color: drop.containsDrag?win.green:win.line
            radius: 20
            DropArea {
                id: drop
                anchors.fill: parent
                onEntered: drag => drag.accepted=drag.hasUrls
                onDropped: event => {
                    if(event.hasUrls){home.api.open(event.urls[0]);event.acceptProposedAction()}
                }
            }
            Column {
                anchors.centerIn: parent; spacing: 12
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: home.api.busy?"Открываем книгу…":drop.containsDrag?"Отпустите файл":
                          Qt.platform.os==="android"?"Выберите книгу DjVu":"Перетащите файл DjVu сюда"
                    color: win.ink; font.pixelSize: home.width<520?17:22; font.weight: Font.DemiBold
                }
                ActionButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    primary: true; text: "Открыть"; visible: !home.api.busy
                    onClicked: win.choose()
                }
                BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: home.api.busy; visible: running }
            }
        }
        Text {
            visible: text.length>0; Layout.fillWidth: true; wrapMode: Text.Wrap
            text: home.api.error; color: win.night?"#ffafa3":"#ac3b2b"
        }
        Text { text: "Недавние"; color: win.ink; font.pixelSize: 20; font.weight: Font.DemiBold }
        ListView {
            id: list
            Layout.fillWidth: true; Layout.fillHeight: true
            clip: true; spacing: 8; model: home.api.recent
            ScrollBar.vertical: ScrollBar {}
            Text {
                visible: !list.count; width: parent.width; wrapMode: Text.Wrap
                color: win.muted; text: "Здесь появятся книги, которые вы открывали."; font.pixelSize: 15
            }
            delegate: Rectangle {
                required property var modelData
                width: list.width; height: 100; radius: 14
                color: hit.containsMouse?win.tint:win.paper
                border.color: win.line
                MouseArea {
                    id: hit; anchors.fill: parent; hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: home.api.open(modelData.url)
                }
                RowLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 14
                    Image { source: modelData.cover; Layout.preferredWidth: 49; Layout.preferredHeight: 70; fillMode: Image.PreserveAspectFit }
                    ColumnLayout {
                        Layout.fillWidth: true; spacing: 7
                        Text {
                            Layout.fillWidth: true; text: modelData.title; textFormat: Text.PlainText
                            font.pixelSize: 16; font.weight: Font.DemiBold; color: win.ink; elide: Text.ElideMiddle
                        }
                        Text {
                            text: (modelData.page+1)+" из "+modelData.total+"   ·   "+Math.round(bar.value*100)+"%"
                            color: win.muted; font.pixelSize: 13
                        }
                        Rectangle {
                            id: bar
                            readonly property real value: (modelData.page+1)/modelData.total
                            Layout.fillWidth: true; height: 4; radius: 2; color: win.line
                            Rectangle { width: parent.width*bar.value; height: 4; radius: 2; color: win.green }
                        }
                    }
                    ActionButton { text: "×"; hint: "Убрать из истории"; onClicked: home.api.forget(modelData.path) }
                }
            }
        }
    }
}
