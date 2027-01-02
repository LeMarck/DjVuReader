#include "reader.h"
#include "localization.h"
#include "recentbooks.h"
#include "windowstate.h"
#include "updates.h"
#include "updatefiles.h"
#include <QTimer>
#include <QFileOpenEvent>
#include <QGuiApplication>
#include <QIcon>
#include <memory>
#include <QRegularExpression>
#include <QQuickWindow>
#include <QTemporaryDir>
#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <QLocalSocket>
#endif
#include <QSslSocket>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#ifdef Q_OS_MACOS
#include <QApplication>
void installApplicationMenu(QQuickWindow *window, Reader &reader);
using ApplicationBase = QApplication;
#else
using ApplicationBase = QGuiApplication;
#endif
class ReaderApplication : public ApplicationBase {
public:
    using ApplicationBase::ApplicationBase;
    QList<QUrl> pending;
    QTimer files;
    bool event(QEvent *event) override {
        if (event->type() != QEvent::FileOpen)
            return ApplicationBase::event(event);
        auto url = static_cast<QFileOpenEvent *>(event)->url();
        if (!url.isLocalFile())
            return false;
        pending.append(url);
        files.start(100);
        return true;
    }
};

int main(int argc, char **argv) {
    ReaderApplication app(argc, argv);
    const bool preflight = app.arguments().value(1) == "--check-tls";
    if (preflight && !QSslSocket::supportsSsl())
        return 1;
    app.setOrganizationName("OpenReader");
    app.setApplicationName("DjVuReader");
    app.setApplicationVersion(READER_VERSION);
    app.setApplicationDisplayName("DjVu Reader");
#if defined(Q_OS_LINUX)
    app.setDesktopFileName("org.openreader.djvu");
#endif
#if !defined(Q_OS_MACOS)
    app.setWindowIcon(QIcon(":/icons/DjVuReader.png"));
#endif
    QQuickStyle::setStyle("Basic");
    std::unique_ptr<QTemporaryDir> temporary;
    if (preflight) {
        temporary = std::make_unique<QTemporaryDir>();
        if (!temporary->isValid())
            return 1;
    }
    const auto folder =
        temporary ? temporary->path() : QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    auto pages = new Pages;
    Reader reader(folder, pages);
    Updates updates(folder);
    QQmlApplicationEngine engine;
    installLocalization(reader, engine);
    engine.addImageProvider("pages", pages);
    engine.setInitialProperties({{"visible", false},
                                 {"reader", QVariant::fromValue(&reader)},
                                 {"updates", QVariant::fromValue(&updates)}});
    engine.loadFromModule("Book", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    if (preflight)
        return reader.error.isEmpty() ? 0 : 1;
    auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (!window)
        return 1;
#ifdef Q_OS_MACOS
    app.setQuitOnLastWindowClosed(false);
#endif
    new WindowState(window, folder);
#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
    RecentBooks recents(reader);
#endif
    QObject::connect(&app.files, &QTimer::timeout, window, [&] {
        if (reader.busy || !window->property("applicationMenuEnabled").toBool() || updates.transferring())
            return;
        app.files.stop();
        QMetaObject::invokeMethod(window, "openBooks", Q_ARG(QVariant, QVariant::fromValue(app.pending)));
        app.pending.clear();
    });
    if (argc == 3 && app.arguments()[1] == "--updated") {
        // A process launch alone does not mean that Qt displayed a working window.
        const QString id = app.arguments()[2];
        QObject::connect(
            window, &QQuickWindow::frameSwapped, &app,
            [id] {
#ifdef Q_OS_WIN
                const auto name =
                    (QStringLiteral("Local\\DjVuReaderReady-") + QString::number(id.toUInt())).toStdWString();
                if (HANDLE ready = OpenEventW(EVENT_MODIFY_STATE, FALSE, name.c_str())) {
                    SetEvent(ready);
                    CloseHandle(ready);
                }
#else
                if (!QRegularExpression("^[0-9a-f]{32}$").match(id).hasMatch())
                    return;
                QLocalSocket ready;
                ready.connectToServer("DjVuReaderReady-" + id);
                ready.waitForConnected(2000);
#endif
            },
            Qt::SingleShotConnection);
        reader.resume();
    } else if (!app.pending.isEmpty())
        app.files.start(100);
    else if (argc > 1 && !app.arguments()[1].startsWith("--"))
        reader.open(QUrl::fromLocalFile(QFileInfo(app.arguments()[1]).absoluteFilePath()));
    else
        reader.resume();
    window->show();
#ifdef Q_OS_MACOS
    if (reader.nativeMenus())
        installApplicationMenu(window, reader);
#endif
    QTimer::singleShot(0, &app, [folder, &app] {
        if (!UpdateFiles::clean(folder))
            QTimer::singleShot(5000, &app, [folder] { UpdateFiles::clean(folder); });
    });
    updates.startup();
    return app.exec();
}
