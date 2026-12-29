#include "windowstate.h"
#include <QGuiApplication>
#include <QScreen>

QRect WindowState::fit(QRect saved, QRect available, QMargins borders, QSize minimum) {
    const int w = qMax(1, available.width() - borders.left() - borders.right());
    const int h = qMax(1, available.height() - borders.top() - borders.bottom());
    QSize size = saved.size().expandedTo(minimum).boundedTo({w, h});
    QPoint offset(qBound(0, saved.x(), qMax(0, w - size.width())),
                  qBound(0, saved.y(), qMax(0, h - size.height())));
    return QRect(available.topLeft() + offset + QPoint(borders.left(), borders.top()), size);
}

int WindowState::choose(const QList<Display> &screens, const Display &saved) {
    int first = -1;
    for (int i = 0; i < screens.size(); ++i) {
        if (screens[i].name != saved.name)
            continue;
        if (screens[i].origin == saved.origin)
            return i;
        if (first < 0)
            first = i;
    }
    return first;
}

void WindowState::restore() {
    const auto saved = settings.value("normal").toRect();
    const auto screens = QGuiApplication::screens();
    QList<Display> displays;
    for (auto screen : screens)
        displays.append(Display{screen->name(), screen->geometry().topLeft()});
    const int index =
        choose(displays, {settings.value("screen").toString(), settings.value("origin").toPoint()});
    auto screen = saved.isValid() && index >= 0 ? screens[index] : window->screen();
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    if (!screen)
        return;
    window->setScreen(screen);
    window->create();
    const auto rect = fit(saved.isValid() ? saved : QRect(QPoint(), window->size()),
                          screen->availableGeometry(), window->frameMargins(), minimum);
    window->setMinimumSize(minimum.boundedTo(rect.size()));
    if (!saved.isValid() || QGuiApplication::platformName().startsWith("wayland"))
        window->resize(rect.size());
    else
        window->setGeometry(rect);
}

WindowState::WindowState(QWindow *w, const QString &folder)
    : QObject(w), settings(folder + "/session.ini", QSettings::IniFormat), window(w),
      minimum(w->minimumSize()) {
    settings.beginGroup("window");
    restore();
#ifdef Q_OS_MACOS
    // Cocoa forwards a Dock reopen as an activation even when already active.
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive && !window->isVisible()) {
            restore();
            window->show();
            window->requestActivate();
        }
    });
#endif
    connect(w, &QWindow::xChanged, this, &WindowState::remember);
    connect(w, &QWindow::yChanged, this, &WindowState::remember);
    connect(w, &QWindow::widthChanged, this, &WindowState::remember);
    connect(w, &QWindow::heightChanged, this, &WindowState::remember);
    connect(w, &QWindow::visibleChanged, this, &WindowState::remember);
}

void WindowState::remember() {
    auto screen = window->screen();
    if (!screen || !window->isVisible() || window->windowState() != Qt::WindowNoState)
        return;
    const auto offset = window->framePosition() - screen->availableGeometry().topLeft();
    settings.setValue("normal", QRect(offset, window->size()));
    settings.setValue("screen", screen->name());
    settings.setValue("origin", screen->geometry().topLeft());
}
