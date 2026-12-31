import QtQuick
import QtQuick.Controls

ProgressBar {
    id: bar
    objectName: "updateProgress"
    required property string phase
    required property int downloaded
    // On Windows the helper owns the animation from 75% onward.
    property bool externalInstaller: Qt.platform.os === "windows"
    readonly property string label: {
        switch (phase) {
        case "Verifying":
            return qsTranslate("Reader", "Проверяем пакет…");
        case "Installing":
            return qsTranslate("Reader", "Устанавливаем обновление…");
        case "Restarting":
            return qsTranslate("Reader", "Перезапускаем приложение…");
        case "Complete":
            return qsTranslate("Reader", "Обновление установлено");
        default:
            return qsTranslate("Reader", "Скачиваем обновление…");
        }
    }
    Accessible.name: label
    padding: 0
    implicitHeight: 6
    // File size is known. Later stages ease towards their limit until confirmed.
    function advance() {
        motion.stop();
        if (!phase) {
            value = 0;
            return;
        }
        let target = .70 * downloaded / 100;
        if (phase === "Verifying")
            target = .74;
        if (phase === "Installing")
            target = .75;
        if (phase === "Restarting")
            target = .95;
        if (phase === "Complete")
            target = 1;
        motion.to = Math.max(value, target);
        motion.duration = phase === "Downloading" ? 100 : 150;
        motion.easing.type = Easing.Linear;
        motion.start();
    }
    onPhaseChanged: advance()
    onDownloadedChanged: if (phase === "Downloading")
        advance()
    NumberAnimation {
        id: motion
        target: bar
        property: "value"
        onFinished: {
            if (bar.phase === "Installing" && bar.externalInstaller)
                return;
            if ((bar.phase === "Installing" && to === .75) || (bar.phase === "Restarting" && to === .95)) {
                to = bar.phase === "Installing" ? .94 : .99;
                duration = bar.phase === "Installing" ? 30000 : 10000;
                easing.type = Easing.OutCubic;
                start();
            }
        }
    }
    background: Rectangle {
        radius: 3
        color: win.kit.line
    }
    contentItem: Item {
        Rectangle {
            width: parent.width * bar.position
            height: parent.height
            radius: 3
            color: win.kit.accent
        }
    }
}
