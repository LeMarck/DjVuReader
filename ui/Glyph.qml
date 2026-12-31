import QtQuick

Item {
    id: icon
    property string name
    property color ink: win.kit.ink
    implicitWidth: win.kit.iconSize
    implicitHeight: win.kit.iconSize
    onNameChanged: drawing.requestPaint()
    onInkChanged: drawing.requestPaint()
    Canvas {
        id: drawing
        width: 72
        height: 72
        transformOrigin: Item.TopLeft
        scale: parent.width / width
        smooth: true
        onPaint: {
            let c = getContext("2d");
            c.reset();
            c.scale(3, 3);
            c.lineWidth = 1.8;
            c.strokeStyle = ink;
            c.lineJoin = "round";
            c.lineCap = "round";
            function circle(x, y, r) {
                c.beginPath();
                c.arc(x, y, r, 0, Math.PI * 2);
                c.stroke();
            }
            function line(p) {
                c.beginPath();
                c.moveTo(p[0], p[1]);
                for (let i = 2; i < p.length; i += 2)
                    c.lineTo(p[i], p[i + 1]);
                c.stroke();
            }
            switch (name) {
            case "lock":
                c.beginPath();
                c.arc(12, 7, 4, Math.PI, 2 * Math.PI);
                c.stroke();
                line([8, 7, 8, 10]);
                line([16, 7, 16, 10]);
                line([5, 10, 19, 10, 19, 21, 5, 21, 5, 10]);
                line([12, 15, 12, 17]);
                break;
            case "file":
                line([5, 2, 14, 2, 19, 7, 19, 22, 5, 22, 5, 2]);
                line([14, 2, 14, 7, 19, 7]);
                line([9, 12, 15, 12]);
                line([9, 16, 13, 16]);
                break;
            case "copy":
                line([8, 8, 21, 8, 21, 21, 8, 21, 8, 8]);
                line([4, 16, 3, 16, 3, 3, 16, 3, 16, 4]);
                break;
            case "warning":
                circle(12, 12, 9);
                line([12, 8, 12, 13]);
                line([12, 16, 12, 16.1]);
                break;
            case "undo":
                line([9, 5, 3, 11, 9, 17]);
                line([3, 11, 14, 11, 18, 12, 20, 15, 21, 19]);
                break;
            case "system":
                line([3, 4, 21, 4, 21, 16, 3, 16, 3, 4]);
                line([12, 16, 12, 20]);
                line([8, 20, 16, 20]);
                break;
            case "info":
                circle(12, 12, 9);
                line([12, 11, 12, 16]);
                line([12, 7, 12, 7.5]);
                break;
            case "speed":
                line([6, 10, 12, 16, 18, 10]);
                break;
            case "refresh":
                c.beginPath();
                c.arc(12, 12, 8, 0, Math.PI * 1.83);
                c.stroke();
                line([13.5, 8, 19.5, 8, 19.5, 2]);
                break;
            case "update":
                line([12, 3, 12, 15]);
                line([7, 10, 12, 15, 17, 10]);
                line([4, 15, 4, 20, 20, 20, 20, 15]);
                break;
            case "search":
            case "loupe":
                circle(10, 10, 7);
                line([15, 15, 21, 21]);
                if (name === "loupe") {
                    line([7, 10, 13, 10]);
                    line([10, 7, 10, 13]);
                }
                break;
            case "folder":
                line([3, 19, 3, 5, 10, 5, 12, 8, 20, 8, 20, 11]);
                line([3, 19, 6, 11, 22, 11, 19, 19, 3, 19]);
                break;
            case "close":
                line([6, 6, 18, 18]);
                line([18, 6, 6, 18]);
                break;
            case "back":
                line([10, 5, 3, 12, 10, 19]);
                line([3, 12, 21, 12]);
                break;
            case "next":
                line([9, 5, 16, 12, 9, 19]);
                break;
            case "previous":
                line([15, 5, 8, 12, 15, 19]);
                break;
            case "plus":
                line([12, 5, 12, 19]);
                line([5, 12, 19, 12]);
                break;
            case "minus":
                line([5, 12, 19, 12]);
                break;
            case "full":
                line([4, 9, 4, 4, 9, 4]);
                line([15, 4, 20, 4, 20, 9]);
                line([4, 15, 4, 20, 9, 20]);
                line([15, 20, 20, 20, 20, 15]);
                break;
            case "toc":
                for (let y of [5, 12, 19]) {
                    line([3, y, 4, y]);
                    line([9, y, 21, y]);
                }
                break;
            case "switches":
                line([3, 7, 7, 7]);
                circle(10, 7, 3);
                line([13, 7, 21, 7]);
                line([3, 17, 11, 17]);
                circle(14, 17, 3);
                line([17, 17, 21, 17]);
                break;
            case "moon":
                c.beginPath();
                c.moveTo(10, 3);
                c.bezierCurveTo(7, 12, 14, 17, 21, 14);
                c.bezierCurveTo(18, 25, 3, 22, 3, 12);
                c.quadraticCurveTo(3, 5, 10, 3);
                c.stroke();
                break;
            case "sun":
                circle(12, 12, 4.5);
                c.translate(12, 12);
                for (let i = 0; i < 8; i++) {
                    line([0, 8, 0, 10]);
                    c.rotate(Math.PI / 4);
                }
                break;
            case "left":
            case "right":
                if (name === "right") {
                    c.translate(24, 0);
                    c.scale(-1, 1);
                }
                line([4, 3, 4, 9, 10, 9]);
                c.beginPath();
                c.arc(12, 12, 8, 3.55, 9.05);
                c.stroke();
                break;
            case "play":
                line([7, 4, 19, 12, 7, 20, 7, 4]);
                break;
            case "pause":
                line([8, 5, 8, 19]);
                line([16, 5, 16, 19]);
                break;
            case "book":
                line([12, 7, 7, 5, 2, 5, 2, 18, 7, 18, 12, 20, 17, 18, 22, 18, 22, 5, 17, 5, 12, 7, 12, 20]);
                break;
            }
        }
    }
}
