import QtQuick

// Mirrored sheets, a cloth binding and a ribbon bookmark.
Item {
    Canvas {
        id: drawing
        width: 900; height: 480
        transformOrigin: Item.TopLeft
        scale: parent.width/width
        smooth: true
        onPaint: {
            let c=getContext("2d")
            c.reset()
            c.scale(3,3)
            function disc(x,y,r,color){
                c.fillStyle=color
                c.beginPath(); c.arc(x,y,r,0,Math.PI*2); c.fill()
            }
            disc(154,88,78,"rgba(24,156,127,0.17)")
            disc(232,40,4,"#ec956b")
            disc(61,117,3,"#1e997f")
            for(let point of [[68,42,8],[242,102,7],[199,19,4]]){
                let [x,y,r]=point
                c.fillStyle="#23977e"
                c.beginPath();c.moveTo(x,y-r)
                for(let i=0;i<4;i++){
                    let angle=i*Math.PI/2
                    c.quadraticCurveTo(x,y,x+r*Math.cos(angle),y+r*Math.sin(angle))
                }
                c.fill()
            }
            c.translate(147,131)
            c.rotate(-.11)
            for(let side of [-1,1]){
                c.save()
                c.scale(side,1)
                for(let i=0;i<5;i++){
                    c.fillStyle=["#07584d","#139378","#9cdccc","#d6f1e7","#fffef8"][i]
                    let w=93-4*i, y=-2*i
                    c.beginPath(); c.moveTo(-.5,5)
                    c.quadraticCurveTo(w*.44,-10+i,w,y)
                    c.lineTo(w-5,y-76)
                    c.quadraticCurveTo(32,-87-6*i,-.5,-70)
                    c.closePath(); c.fill()
                }
                c.lineWidth=2.3; c.lineCap="round"; c.strokeStyle="#b6d6cc"
                for(let i=0;i<5;i++){
                    c.beginPath(); c.moveTo(14,-60+i*9)
                    c.quadraticCurveTo(33,-71+i*9,60,-67+i*9); c.stroke()
                }
                c.restore()
            }
            c.fillStyle="#ef875b"
            c.beginPath();c.moveTo(30,-86);c.lineTo(45,-87);c.lineTo(49,-43)
            c.lineTo(41,-50);c.lineTo(34,-43);c.fill()
        }
    }
}
