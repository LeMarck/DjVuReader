// Run "swift make-icon.swift" from assets/ to generate the library mark, Icon
// Composer layers, PNG and ICO. Copy the actool-generated ICNS after building.
import AppKit

// The same paths drive all three platforms. The cutouts in both back pages
// must clear the opening of the D, even when macOS offsets the glass layers.
let hole = "M278 196V476H420Q560 476 560 300V196Z"
let rear = hole + "M119 222Q119 181 163 181H372C673 181 653 626 370 626H170Q119 626 119 574Z"
let page = hole + "M151 180Q151 139 192 139H372C679 139 658 592 388 592H202Q151 592 151 540Z"
let ribbon = "M226 555H300V668L263 637L226 668Z"
let front = "M184 136Q184 102 217 102H386C693 102 697 558 390 558H224Q184 558 184 518ZM299 215V451H390C539 451 537 215 390 215Z"
let tile = "M192 0H542Q734 0 734 192V542Q734 734 542 734H192Q0 734 0 542V192Q0 0 192 0Z"

func path(_ shape: String, _ fill: String) -> String {
    #"<path fill-rule="evenodd" fill="\#(fill)" d="\#(shape)"/>"#
}

func svg(_ body: String, padding: Int = 0) -> Data {
    let edge = 734 + 2 * padding
    let markup = """
    <svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="\(-padding) \(-padding) \(edge) \(edge)">
    \(body)
    </svg>

    """
    return Data(markup.utf8)
}

let pages = path(rear, "#54c8ac") + "\n" + path(page, "#a6ebd9")
let bookmark = path(ribbon, "#ff9e00")
let letter = path(front, "#ffffff")
let background = ##"<rect width="734" height="734" rx="212" fill="#087968"/>"##
try save(svg([background, pages, bookmark, letter].joined(separator: "\n")), "../ui/library-mark.svg")
for (name, body) in [("Cover", pages), ("Bookmark", bookmark), ("Pages", letter)] {
    try save(svg(body, padding: 92), "DjVuReader.icon/Assets/\(name).svg")
}

func layer(_ shape: String, _ colors: [String], vertical: Bool = false) -> NSImage {
    let stops = colors.enumerated().map { index, color in
        let offset = Double(index) / Double(colors.count - 1)
        return #"<stop offset="\#(offset)" stop-color="\#(color)"/>"#
    }.joined()
    let gradient = #"<defs><linearGradient id="g" x2="\#(vertical ? 0 : 0.28)" y2="1">\#(stops)</linearGradient></defs>"#
    return NSImage(data: svg(gradient + path(shape, "url(#g)")))!
}

let layers = [
    layer(tile, ["#01d9b2", "#008975", "#00594e"]),
    layer(rear, ["#bef7e3", "#8be7cd"]),
    layer(page, ["#edfdef", "#cbf5e1"]),
    layer(ribbon, ["#b44b00", "#ffa900", "#ff8500"], vertical: true),
    layer(front, ["#fffaf1", "#faf2e7"])
]

func drawIcon(_ pixels: Int) {
    let size = CGFloat(pixels)
    for (index, image) in layers.enumerated() {
        NSGraphicsContext.saveGraphicsState()
        if index != 0 && pixels > 24 {
            let shadow = NSShadow()
            shadow.shadowOffset = NSSize(width: 0, height: -(index == 1 ? 23 : 10) * size / 734)
            shadow.shadowBlurRadius = (index == 1 ? 20 : 10) * size / 734
            shadow.shadowColor = NSColor(srgbRed: 0, green: 0.17, blue: 0.14, alpha: 0.5)
            shadow.set()
        }
        image.draw(in: NSRect(x: 0, y: 0, width: size, height: size))
        NSGraphicsContext.restoreGraphicsState()
    }
}

func render(_ n: Int) -> Data {
    let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: n, pixelsHigh: n, bitsPerSample: 8,
        samplesPerPixel: 4, hasAlpha: true, isPlanar: false, colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
    NSGraphicsContext.saveGraphicsState()
    NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)
    drawIcon(n)
    NSGraphicsContext.restoreGraphicsState()
    return rep.representation(using: .png, properties: [:])!
}

func save(_ data: Data, _ name: String) throws {
    let path = URL(fileURLWithPath: name)
    try FileManager.default.createDirectory(at: path.deletingLastPathComponent(), withIntermediateDirectories: true)
    try data.write(to: path)
}

try save(render(512), "DjVuReader.png")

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
