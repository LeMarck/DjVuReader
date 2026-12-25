import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: view
    objectName: "viewer"
    property var book
    property bool ready: false
    property real zoom: 1
    property real previousWidth: 0
    onSheetWidthChanged: {
        if(ready && previousWidth>0){
            let ratio=sheetWidth/previousWidth
            scroll.contentY=Math.max(0,scroll.contentY*ratio)
        }
        previousWidth=sheetWidth
    }
    property var offsets: [0]
    readonly property int count: book ? book.total : 0
    readonly property real sheetWidth: Math.max(1,Math.min(1050,scroll.width-(width<600?12:48))*zoom)
    readonly property int page: locate(scroll.contentY)
    function pageTop(i){ return offsets[i]*sheetWidth+i*12 }
    function locate(y){
        let lo=0, hi=count
        while(lo+1<hi){
            let mid=(lo+hi)>>1
            if(pageTop(mid)<=y+.5) lo=mid
            else hi=mid
        }
        return lo
    }
    function fraction(){return Math.max(0,(scroll.contentY-pageTop(page))/(pageTop(page+1)-pageTop(page)))}
    function horizontal(){return scroll.contentX/Math.max(1,scroll.contentWidth-scroll.width)}
    function jump(i,f=0,x=0){
        if(i<0 || i>=count) return
        scroll.cancelFlick()
        scroll.contentY=Math.min(Math.max(0,scroll.contentHeight-scroll.height),pageTop(i)+f*(pageTop(i+1)-pageTop(i)))
        scroll.contentX=Math.max(0,scroll.contentWidth-scroll.width)*x
        scroll.forceActiveFocus()
    }
    function magnify(z){
        let i=page, f=fraction(), x=scroll.contentWidth>scroll.width?horizontal():.5
        zoom=Math.max(1,Math.min(4,z))
        saveLater.restart()
        jump(i,f,x)
    }
    function goBack(){ if(toc.opened) toc.close(); else win.leave() }
    function persist(){ if(ready) win.reader.save(page,fraction(),zoom,horizontal()) }
    Component.onCompleted: {
        book=win.reader.book
        let a=[0]
        for(let r of book.ratios) a.push(a[a.length-1]+r)
        offsets=a
        zoom=book.zoom
        Qt.callLater(function(){
            jump(book.page,book.fraction,book.horizontal)
            ready=true
        })
    }
    Timer { id: saveLater; interval: 180; onTriggered: view.persist() }
    Rectangle {
        id: header
        width: parent.width; height: 56; color: win.paper
        RowLayout {
            anchors.fill: parent; anchors.margins: 6; spacing: 1
            ActionButton { text: "←"; hint: "К библиотеке"; onClicked: win.leave() }
            Text {
                Layout.fillWidth: true; text: view.book?view.book.title:""; textFormat: Text.PlainText
                elide: Text.ElideMiddle; color: win.ink; font.pixelSize: 15; font.weight: Font.DemiBold
            }
            ActionButton {
                objectName: "contents"
                visible: !!view.book && view.book.outline.length>0
                text: "☰"; hint: "Содержание"; onClicked: toc.open()
            }
            ActionButton { text: "−"; hint: "Уменьшить"; onClicked: view.magnify(view.zoom/1.2) }
            ActionButton { text: Math.round(view.zoom*100)+"%"; hint: "По ширине"; onClicked: view.magnify(1) }
            ActionButton { text: "+"; hint: "Увеличить"; onClicked: view.magnify(view.zoom*1.2) }
        }
    }
    Flickable {
        id: scroll
        objectName: "scroll"
        anchors { top: header.bottom; bottom: footer.top; left: parent.left; right: parent.right }
        clip: true
        contentWidth: Math.max(width,view.sheetWidth)
        contentHeight: view.count && view.offsets.length>view.count ? Math.max(view.pageTop(view.count),view.pageTop(view.count-1)+height) : 0
        boundsBehavior: Flickable.StopAtBounds
        onContentYChanged: if(view.ready) saveLater.restart()
        onContentXChanged: if(view.ready) saveLater.restart()
        ScrollBar.vertical: ScrollBar {}
        ScrollBar.horizontal: ScrollBar {}
        Keys.onPressed: event => {
            let step=height*.9
            switch(event.key){
            case Qt.Key_Down: step=50; break
            case Qt.Key_Up: step=-50; break
            case Qt.Key_PageUp: step=-step; break
            case Qt.Key_PageDown: case Qt.Key_Space: break
            case Qt.Key_Home: view.jump(0); return
            case Qt.Key_End: view.jump(view.count-1); return
            default: return
            }
            contentY=Math.max(0,Math.min(contentHeight-height,contentY+step))
            event.accepted=true
        }
        WheelHandler {
            acceptedModifiers: Qt.ControlModifier
            target: null
            onWheel: event => view.magnify(view.zoom*(event.angleDelta.y>0?1.12:1/1.12))
        }
        PinchHandler {
            target: null
            property real starting: 1
            onActiveChanged: if(active) starting=view.zoom
            onActiveScaleChanged: if(active) view.magnify(starting*activeScale)
        }
        Repeater {
            model: view.offsets.length-1
            delegate: Loader {
                id: sheet
                required property int index
                x: (scroll.contentWidth-width)/2
                y: view.pageTop(index)
                width: view.sheetWidth
                height: view.book.ratios[index]*width
                active: y+height>=scroll.contentY-400 && y<scroll.contentY+scroll.height+400
                sourceComponent: Rectangle {
                    color: "white"
                    Image {
                        id: scan
                        anchors.fill: parent
                        cache: false
                        asynchronous: true
                        sourceSize.width: Math.min(4096,Math.ceil(width*Screen.devicePixelRatio/128)*128)
                        source: "image://pages/"+view.book.serial+"/"+sheet.index
                    }
                    Text {
                        anchors.centerIn: parent; color: "#59716c"
                        visible: scan.status!==Image.Ready
                        text: scan.status===Image.Error?"Ошибка страницы":String(sheet.index+1)
                    }
                }
            }
        }
    }
    Rectangle {
        id: footer
        anchors.bottom: parent.bottom
        width: parent.width; height: 54; color: win.paper
        RowLayout {
            anchors.fill: parent; anchors.margins: 10; spacing: 8
            TextField {
                id: number
                Layout.preferredWidth: 62
                horizontalAlignment: TextInput.AlignHCenter
                color: win.ink; font.pixelSize: 14
                background: Rectangle { radius: 8; color: win.tint }
                validator: IntValidator { bottom: 1; top: view.count }
                inputMethodHints: Qt.ImhDigitsOnly
                onAccepted: view.jump(Number(text)-1)
                onActiveFocusChanged: if(activeFocus) selectAll()
                Binding on text { when: !number.activeFocus; value: String(view.page+1); restoreMode: Binding.RestoreNone }
            }
            Text { text: "/ "+view.count; color: win.muted }
            Slider {
                id: progress
                Layout.fillWidth: true; Layout.minimumWidth: 40
                from: 0; to: Math.max(1,view.count-1); stepSize: 1
                value: view.page; enabled: view.count>1
                onMoved: view.jump(Math.round(value))
                background: Rectangle {
                    x: progress.leftPadding; y: (progress.height-height)/2
                    width: progress.availableWidth; height: 4; radius: 2; color: win.line
                    Rectangle { width: parent.width*progress.visualPosition; height: 4; color: win.green; radius: 2 }
                }
                handle: Rectangle {
                    x: progress.leftPadding+progress.visualPosition*(progress.availableWidth-width)
                    y: (progress.height-height)/2
                    width: 14; height: 14; radius: 7; color: win.green
                }
            }
            Text { text: Math.round((view.page+1)*100/Math.max(1,view.count))+"%"; color: win.green; font.bold: true }
        }
    }
    Drawer {
        id: toc
        objectName: "drawer"
        width: Math.min(view.width*.9,390); height: view.height
        background: Rectangle {color: win.paper}
        ListView {
            anchors.fill: parent; clip: true
            model: view.book?view.book.outline:[]
            header: Label { text: "Содержание"; padding: 18; font.bold: true; font.pixelSize: 21; color: win.ink }
            delegate: ItemDelegate {
                required property var modelData
                width: ListView.view.width
                leftPadding: 16+Math.min(5,modelData.depth)*14
                contentItem: RowLayout {
                    Text {
                        Layout.fillWidth: true; wrapMode: Text.Wrap
                        text: modelData.title; textFormat: Text.PlainText
                        font.pixelSize: 15; color: win.ink
                    }
                    Text { text: modelData.page+1; color: win.green }
                }
                background: Rectangle { color: parent.hovered||modelData.page===view.page?win.tint:win.paper }
                onClicked: { view.jump(modelData.page); toc.close() }
            }
        }
    }
}
