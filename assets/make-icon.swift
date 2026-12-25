// Regenerate Windows, Linux and Android artwork from assets/ with "swift make-icon.swift".
// The macOS version is maintained separately in DjVuReader.icon with Icon Composer.
import AppKit

func color(_ hex: Int, _ alpha: CGFloat = 1) -> NSColor {
    NSColor(srgbRed: CGFloat(hex >> 16) / 255, green: CGFloat(hex >> 8 & 255) / 255,
            blue: CGFloat(hex & 255) / 255, alpha: alpha)
}

func gradient(_ path: NSBezierPath, _ colors: [Int], angle: CGFloat = 90) {
    NSGradient(colors: colors.map { color($0) })!.draw(in: path, angle: angle)
}

func shadow(_ radius: CGFloat, _ down: CGFloat, _ alpha: CGFloat, draw: () -> Void) {
    NSGraphicsContext.saveGraphicsState()
    let shade = NSShadow()
    shade.shadowOffset = NSSize(width: 0, height: -down)
    shade.shadowBlurRadius = radius
    shade.shadowColor = color(0x002c29, alpha)
    shade.set()
    draw()
    NSGraphicsContext.restoreGraphicsState()
}

// Draw in a 1024-point, top-left coordinate system.
func drawIcon(_ pixels: Int, foreground: Bool) {
    let a = NSAffineTransform()
    a.translateX(by: 0, yBy: CGFloat(pixels))
    let scale = CGFloat(pixels) / 1024
    a.scaleX(by: scale, yBy: -scale)
    a.concat()
    if foreground {
        let a = NSAffineTransform()
        a.translateX(by: 128, yBy: 128)
        a.scale(by: 0.75)
        a.concat()
    }
    if !foreground {
        let tile = NSBezierPath()
        tile.move(to: NSPoint(x: 512, y: 100))
        for turn in 0..<4 {
            func point(_ x: CGFloat, _ y: CGFloat) -> NSPoint {
                var p = NSPoint(x: x, y: y)
                for _ in 0..<turn { p = NSPoint(x: 1024-p.y, y: p.x) }
                return p
            }
            tile.line(to: point(655,100))
            tile.curve(to: point(863,161), controlPoint1: point(773,100), controlPoint2: point(816,119))
            tile.curve(to: point(924,369), controlPoint1: point(905,208), controlPoint2: point(924,251))
            tile.line(to: point(924,512))
        }
        tile.close()
        shadow(18 * scale, 10 * scale, 0.30) { color(0x004940).setFill(); tile.fill() }
        gradient(tile, [0x40ceb1,0x149a85,0x087564,0x044e49], angle: 72)
        color(0xffffff,0.28).setStroke()
        tile.lineWidth = 3
        tile.stroke()

    }
    // Reflect the two leaves around the spine. Simplify the smallest Dock sizes.
    let small = pixels <= 32
    let gap: CGFloat = small ? 19 : 6
    for side in [1,-1] {
        NSGraphicsContext.saveGraphicsState()
        if side == -1 {
            let flip = NSAffineTransform()
            flip.translateX(by: 1024, yBy: 0)
            flip.scaleX(by: -1,yBy: 1)
            flip.concat()
        }
        let cover = NSBezierPath()
        cover.move(to: NSPoint(x: 512-gap, y: 759))
        cover.curve(to: NSPoint(x: 248, y: 712), controlPoint1: NSPoint(x: 423,y: 714), controlPoint2: NSPoint(x: 337,y: 705))
        cover.curve(to: NSPoint(x: 216,y: 683), controlPoint1: NSPoint(x: 230,y: 714), controlPoint2: NSPoint(x: 216,y: 702))
        cover.line(to: NSPoint(x: 216,y: 370))
        cover.curve(to: NSPoint(x: 258,y: 334), controlPoint1: NSPoint(x: 216,y: 345), controlPoint2: NSPoint(x: 229,y: 334))
        cover.line(to: NSPoint(x: 512-gap,y: 393))
        cover.close()
        if !small {
            shadow(18*scale,16*scale,0.46) { color(0x88dacc).setFill();cover.fill() }
            gradient(cover,[0xb9f9e9,0x71bfb8,0x569992],angle: 0)
        }

        let edge: CGFloat = small ? 216 : 249
        let paper = NSBezierPath()
        paper.move(to: NSPoint(x: 512-gap, y: small ? 738 : 726))
        paper.curve(to: NSPoint(x: edge+26, y: 666),controlPoint1: NSPoint(x: 421,y: 670), controlPoint2: NSPoint(x: 341,y: 659))
        paper.curve(to: NSPoint(x: edge, y: 642), controlPoint1: NSPoint(x: edge+10,y: 668),controlPoint2: NSPoint(x: edge,y: 658))
        paper.line(to: NSPoint(x: edge,y: 318))
        paper.curve(to: NSPoint(x: edge+27,y: 289),controlPoint1: NSPoint(x: edge,y: 301), controlPoint2: NSPoint(x: edge+10,y: 292))
        paper.curve(to: NSPoint(x: 512-gap,y: 349), controlPoint1: NSPoint(x: 349,y: 275),controlPoint2: NSPoint(x: 427,y: 293))
        paper.close()
        shadow(9*scale,7*scale,0.29) { NSColor.white.setFill(); paper.fill() }
        gradient(paper, [0xe8f5f4,0xffffff,0xfffef9,0xeaf5f3,0xc0dad8],angle:0)
        NSGraphicsContext.restoreGraphicsState()
    }
    let ribbon = NSBezierPath()
    let width: CGFloat = small ? 96 : 72
    ribbon.move(to: NSPoint(x: 658-width/2,y: 292))
    ribbon.curve(to: NSPoint(x: 658+width/2,y: 285),controlPoint1: NSPoint(x: 641,y: 287),controlPoint2: NSPoint(x: 675,y: 284))
    ribbon.line(to: NSPoint(x: 658+width/2,y: 469))
    ribbon.line(to: NSPoint(x: 658,y: 439))
    ribbon.line(to: NSPoint(x: 658-width/2,y: 469))
    ribbon.close()
    shadow(6*scale,4*scale,0.28) { color(0xe98e22).setFill(); ribbon.fill() }
    gradient(ribbon,[0xffd26b,0xffac37,0xf0881d])
}

func render(_ n: Int, foreground: Bool = false) -> Data {
    let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: n, pixelsHigh: n, bitsPerSample: 8,
        samplesPerPixel: 4, hasAlpha: true, isPlanar: false, colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
    NSGraphicsContext.saveGraphicsState()
    NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)
    drawIcon(n, foreground: foreground)
    NSGraphicsContext.restoreGraphicsState()
    return rep.representation(using: .png, properties: [:])!
}

func save(_ data: Data, _ name: String) throws {
    let path = URL(fileURLWithPath: name)
    try FileManager.default.createDirectory(at: path.deletingLastPathComponent(), withIntermediateDirectories: true)
    try data.write(to: path)
}

try save(render(512), "DjVuReader.png")
for (density, size) in [("mdpi",48),("hdpi",72),("xhdpi",96),("xxhdpi",144),("xxxhdpi",192)] {
    let res = "android/res"
    try save(render(size), "\(res)/mipmap-\(density)/ic_launcher.png")
    try save(render(size * 9 / 4, foreground: true), "\(res)/drawable-\(density)/book.png")
}

// ICO directory entries point at PNG data. A zero width denotes 256 pixels.
func bytes(_ n: Int, count: Int) -> Data {
    Data((0..<count).map { UInt8(truncatingIfNeeded: n >> ($0 * 8)) })
}
let sizes = [16,20,24,32,40,48,64,96,128,256]
var directory = Data([0,0,1,0,UInt8(sizes.count),0])
var images = Data()
for n in sizes {
    let png = render(n)
    let side = UInt8(truncatingIfNeeded: n)
    directory += Data([side,side,0,0,1,0,32,0])
    directory += bytes(png.count, count: 4)
    directory += bytes(6 + 16 * sizes.count + images.count, count: 4)
    images += png
}
try save(directory + images, "DjVuReader.ico")
