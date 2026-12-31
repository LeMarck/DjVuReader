import QtQuick

QtObject {
    required property bool night
    readonly property color ink: night ? "#f0f3f5" : "#19292c"
    readonly property color muted: night ? "#a3b2b6" : "#607177"
    readonly property color paper: night ? "#202729" : "#ffffff"
    readonly property color accent: night ? "#68dec5" : "#087867"
    readonly property color tint: night ? "#2c4945" : "#e0f3ed"
    readonly property color line: night ? "#354044" : "#dfe6e7"
    readonly property color soft: night ? "#2b3437" : "#eef2f3"
    readonly property color primary: "#087968"
    readonly property color primaryHover: "#06675b"
    readonly property color warning: night ? "#ffafa3" : "#ac3b2b"
    readonly property color libraryBackground: night ? "#171d20" : "#f8fafa"
    readonly property color pageBackground: night ? "#121618" : "#e5eaec"
    readonly property color notice: night ? "#304043" : "#1a3031"
    readonly property color noticeBorder: night ? "#45585b" : "transparent"

    readonly property int buttonHeight: 40
    readonly property int compactHeight: 34
    readonly property int buttonRadius: 9
    readonly property int dialogRadius: 18
    readonly property int headerHeight: 60
    readonly property int iconSize: 20
    readonly property int tooltipDelay: 450
}
