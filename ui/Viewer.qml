import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: view
    objectName: "viewer"
    property var book
    property bool ready: false
    property real zoom: 1
    property int mode: 0
    readonly property int tone: win.reader.theme
    property int turns: 0
    property bool trim: false
    property int brightness: 0
    property int contrast: 0
    property int speed: 40
    property bool loupe: false
    property bool playing: false
    property int selected: 0
    property bool showBars: false
    readonly property bool full: win.visibility===Window.FullScreen
    readonly property bool bars: !full || showBars
    readonly property int count: book ? book.total : 0
    readonly property int columns: mode===2 ? 2 : 1
    readonly property int first: selected-selected%columns
    readonly property int page: mode ? selected : locate(scroll.contentY)
    readonly property var offsets: {
        let a=[0]
        for(let i=0;i<count;++i) a.push(a[i]+ratio(i))
        return a
    }
    function ratio(i){
        let r=book.ratios[i]
        return turns%2 ? 1/r : r
    }
    readonly property real sheetWidth: {
        let w=Math.max(1,scroll.width-(width<600?12:48))
        if(!mode || !count) return Math.min(1050,w)*zoom
        let r=ratio(first)
        if(columns===2 && first+1<count) r=Math.max(r,ratio(first+1))
        return Math.max(1,Math.min((w-12*(columns-1))/columns,(scroll.height-12)/r))*zoom
    }
    readonly property real rowWidth: sheetWidth*(mode?Math.min(columns,count-first):1)
                                         +(mode===2 && first+1<count?12:0)
    readonly property real rowHeight: mode && count ? sheetWidth*Math.max(ratio(first),
        columns===2 && first+1<count?ratio(first+1):0) : 0
    function imageUrl(index){
        return "image://pages/"+[book.serial,index,turns,Number(trim),tone,brightness,contrast].join("/")
    }
    function pageTop(i){ return offsets[i]*sheetWidth+i*12 }
    function locate(y,w=sheetWidth){
        let lo=0, hi=count
        while(lo+1<hi){
            let mid=(lo+hi)>>1
            if(offsets[mid]*w+mid*12<=y+.5) lo=mid
            else hi=mid
        }
        return lo
    }
    function fraction(){
        if(mode) return scroll.contentY/Math.max(1,scroll.contentHeight-scroll.height)
        return Math.max(0,(scroll.contentY-pageTop(page))/(pageTop(page+1)-pageTop(page)))
    }
    function horizontal(){return scroll.contentX/Math.max(1,scroll.contentWidth-scroll.width)}
    function jump(i,f=0,x=0){
        if(i<0 || i>=count) return
        scroll.cancelFlick()
        motion.elapsed=0
        selected=i
        let limit=Math.max(0,scroll.contentHeight-scroll.height)
        scroll.contentY=mode ? f*limit : Math.min(limit,pageTop(i)+f*(pageTop(i+1)-pageTop(i)))
        scroll.contentX=Math.max(0,scroll.contentWidth-scroll.width)*x
        scroll.forceActiveFocus()
        if(ready) saveLater.restart()
    }
    function step(direction){
        jump((mode?first:page)+direction*columns)
    }
    function configure(layout,rotation,z){
        let i=page, f=layout===mode?fraction():0
        let x=scroll.contentWidth>scroll.width?horizontal():.5
        mode=layout
        turns=(rotation+4)%4
        zoom=Math.max(1,Math.min(4,z))
        jump(i,f,x)
    }
    function magnify(z){ configure(mode,turns,z) }
    function goBack(){
        if(panel.visible) panel.close()
        else if(toc.visible) toc.close()
        else if(loupe) loupe=false
        else if(playing) playing=false
        else if(full) win.toggleFull()
        else win.leave()
    }
    function persist(){
        if(!ready) return
        win.reader.save(page,fraction(),zoom,horizontal())
        win.reader.saveDisplay({mode,turns,trim,brightness,contrast,speed})
    }
    Component.onCompleted: {
        book=win.reader.book
        let d=book.display
        mode=d.mode || 0
        turns=d.turns || 0
        trim=!!d.trim
        brightness=d.brightness || 0
        contrast=d.contrast || 0
        speed=d.speed || 40
        zoom=book.zoom
        Qt.callLater(restore)
    }
    function restore(){
        jump(book.page,book.fraction,book.horizontal)
        ready=true
    }
    onFullChanged: showBars=false
    onReadyChanged: if(ready) scroll.oldWidth=scroll.width
    onPlayingChanged: if(!playing) saveLater.restart()
    Timer { id: saveLater; interval: 180; onTriggered: view.persist() }
    Timer {
        interval: 1000; repeat: true; running: view.playing
        onTriggered: view.persist()
    }
    Timer {
        interval: 16; repeat: true
        running: view.playing && !win.updatePanelVisible && !panel.visible && !toc.visible && !scroll.moving
                 && Qt.application.state===Qt.ApplicationActive
        property real elapsed: 0
        onRunningChanged: elapsed=0
        onTriggered: view.advance(interval)
        id: motion
        objectName: "autoScrollTimer"
    }
    function advance(ms){
        let limit=mode ? scroll.contentHeight-scroll.height
                       : Math.max(0,pageTop(count)-scroll.height)
        if(scroll.contentY<limit-.01){
            scroll.contentY=Math.min(limit,scroll.contentY+speed*ms/1000)
        } else if(mode && first+columns<count){
            motion.elapsed+=ms
            if(motion.elapsed>=scroll.height*1000/speed){
                motion.elapsed=0
                step(1)
            }
        } else playing=false
    }
    ReadingPanel {
        id: panel
        viewer: view
        onClosed: { view.persist(); scroll.forceActiveFocus() }
    }
    Rectangle {
        anchors.fill: parent
        color: view.tone===1?"#141619":"#e6dcc9"
        visible: view.tone!==0
    }
    Rectangle {
        id: header
        visible: view.bars
        width: parent.width; height: visible?56:0; color: win.paper
        RowLayout {
            anchors.fill: parent; anchors.margins: 10; spacing: 5
            ActionButton { glyph: "back"; hint: "К библиотеке"; onClicked: win.leave() }
            Text {
                Layout.fillWidth: true; text: view.book?view.book.title:""; textFormat: Text.PlainText
                elide: Text.ElideMiddle; color: win.ink; font.pixelSize: 15; font.weight: Font.DemiBold
            }
            ActionButton {
                objectName: "contents"
                visible: !!view.book && view.book.outline.length>0
                glyph: "toc"; hint: "Содержание"; onClicked: toc.open()
            }
            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 20; color: win.line; Layout.leftMargin: 5; Layout.rightMargin: 5 }
            ActionButton { glyph: "minus"; hint: "Уменьшить"; onClicked: view.magnify(view.zoom/1.2) }
            ActionButton { text: Math.round(view.zoom*100)+"%"; hint: view.mode?"Вписать страницу":"По ширине"; onClicked: view.magnify(1) }
            ActionButton { glyph: "plus"; hint: "Увеличить"; onClicked: view.magnify(view.zoom*1.2) }
            ActionButton { objectName: "fullscreen"; glyph: "full"; hint: view.full?"Выйти из полного экрана · F11":"Полный экран · F11"; onClicked: win.toggleFull() }
            ActionButton { objectName: "display"; glyph: "switches"; hint: "Настройки чтения"; onClicked: panel.open() }
        }
    }
    Flickable {
        id: scroll
        objectName: "scroll"
        anchors { top: header.bottom; bottom: footer.top; left: parent.left; right: parent.right }
        clip: true
        contentWidth: Math.max(width,view.rowWidth)
        contentHeight: view.mode ? Math.max(height,view.rowHeight) : view.count && view.offsets.length>view.count ? Math.max(view.pageTop(view.count),view.pageTop(view.count-1)+height) : 0
        property real oldWidth: 0
        onWidthChanged: {
            if(view.ready && !view.mode && oldWidth>0){
                let before=Math.max(1,Math.min(1050,oldWidth-(oldWidth<600?12:48)))*view.zoom
                let after=Math.max(1,Math.min(1050,width-(width<600?12:48)))*view.zoom
                let i=view.locate(contentY,before)
                contentY=Math.max(0,(contentY-i*12)*after/before+i*12)
            }
            oldWidth=width
        }
        boundsBehavior: Flickable.StopAtBounds
        onContentYChanged: if(view.ready && !view.playing) saveLater.restart()
        onContentXChanged: if(view.ready) saveLater.restart()
        ScrollBar.vertical: ScrollBar {}
        ScrollBar.horizontal: ScrollBar {}
        Keys.onPressed: event => {
            let step=height*.9
            let key=event.key
            if(key===Qt.Key_Left || key===Qt.Key_Right ||
                    (view.mode && [Qt.Key_PageUp,Qt.Key_PageDown,Qt.Key_Space].includes(key))){
                view.step(key===Qt.Key_Left || key===Qt.Key_PageUp?-1:1)
                event.accepted=true
                return
            }
            switch(key){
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
        TapHandler { enabled: view.full && !view.loupe; onTapped: view.showBars=!view.showBars }
        DragHandler {
            target: null
            enabled: view.mode!==0 && view.zoom===1 && !view.loupe
            yAxis.enabled: false
            onActiveChanged: if(!active && Math.abs(translation.x)>45) view.step(translation.x<0?1:-1)
        }
        Repeater {
            model: view.count
            delegate: Loader {
                id: sheet
                required property int index
                x: (scroll.contentWidth-view.rowWidth)/2+(view.mode?(index-view.first)*(width+12):0)
                y: view.mode ? (scroll.contentHeight-height)/2 : view.pageTop(index)
                width: view.sheetWidth
                height: view.ratio(index)*width
                active: view.mode ? index>=view.first && index<view.first+view.columns
                                  : y+height>=scroll.contentY-400 && y<scroll.contentY+scroll.height+400
                sourceComponent: Rectangle {
                    color: view.tone===1?"#202225":view.tone===2?"#fae8c5":"white"
                    Image {
                        id: scan
                        anchors.fill: parent
                        cache: false
                        asynchronous: true
                        sourceSize.width: Math.min(4096,Math.ceil(width*(view.loupe?2:1)*Screen.devicePixelRatio/128)*128)
                        source: view.imageUrl(sheet.index)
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
    Item {
        anchors.fill: scroll
        visible: view.loupe
        clip: true
        MouseArea {
            id: pointer
            enabled: view.loupe
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.CrossCursor
        }
        Rectangle {
            visible: pointer.containsMouse || pointer.pressed
            width: Math.min(290,parent.width-8); height: Math.min(170,parent.height-8)
            x: Math.max(0,Math.min(parent.width-width,pointer.mouseX-width/2))
            y: Math.max(0,Math.min(parent.height-height,pointer.mouseY-height/2))
            color: win.green; radius: 5
            ShaderEffectSource {
                anchors.fill: parent; anchors.margins: 3
                sourceItem: scroll
                sourceRect: Qt.rect(pointer.mouseX-width/4,pointer.mouseY-height/4,width/2,height/2)
            }
        }
    }
    ActionButton {
        anchors.right: parent.right; anchors.top: scroll.top; anchors.margins: 10
        visible: view.loupe || view.playing
        primary: true
        text: view.loupe?"Закрыть лупу":"Пауза"
        onClicked: { view.loupe=false; view.playing=false }
    }
    Rectangle {
        id: footer
        visible: view.bars
        anchors.bottom: parent.bottom
        width: parent.width; height: visible?50:0; color: win.paper
        RowLayout {
            anchors.fill: parent; anchors.margins: 10; spacing: 8
            ActionButton { visible: view.mode!==0; glyph: "previous"; hint: "Назад"; enabled: view.first>0; onClicked: view.step(-1) }
            TextField {
                id: number
                Layout.preferredWidth: 52; Layout.preferredHeight: 30
                horizontalAlignment: TextInput.AlignHCenter
                color: win.ink; font.pixelSize: 14
                background: Rectangle { radius: 7; color: win.soft; border.color: number.activeFocus?win.green:"transparent" }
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
                    width: 12; height: 12; radius: 6; color: win.green
                }
            }
            ActionButton { visible: view.mode!==0; glyph: "next"; hint: "Вперёд"; enabled: view.first+view.columns<view.count; onClicked: view.step(1) }
            Text { visible: !view.mode || view.width>400; text: Math.round((view.page+1)*100/Math.max(1,view.count))+"%"; color: win.green; font.bold: true }
        }
    }
    Drawer {
        id: toc
        interactive: !!view.book && view.book.outline.length>0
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
