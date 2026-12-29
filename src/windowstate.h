#pragma once
#include <QWindow>
#include <QSettings>

// Store the normal client size and frame position relative to the work area.
// Positions can be negative on multi-monitor desktops.
class WindowState : public QObject {
public:
    WindowState(QWindow *window, const QString &folder);
    static QRect fit(QRect saved, QRect available, QMargins borders, QSize minimum);
    struct Display {
        QString name;
        QPoint origin;
    };
    static int choose(const QList<Display> &screens, const Display &saved);

private:
    QSettings settings;
    QWindow *window;
    const QSize minimum;
    void restore();
    void remember();
};
