#include "reader.h"
#include "textfixture.h"
#include "localization.h"
#ifdef Q_OS_MACOS
#include "recentbooks.h"
#include <QFileOpenEvent>
#endif
#include "windowstate.h"
#include "updates.h"
#include "release_reply.h"
#include <QtTest>
#include <QSqlQuery>
#include <QCryptographicHash>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QStyleHints>
#include <QAccessible>
#include <QClipboard>
#include <QQuickItem>

// Exercise the real popup without downloading or installing software.
class UpdatePreview : public Updates {
    Q_OBJECT
    Q_PROPERTY(QString phase MEMBER current NOTIFY previewChanged)
    Q_PROPERTY(QString error MEMBER message NOTIFY previewChanged)
    Q_PROPERTY(QString failure MEMBER problem NOTIFY previewChanged)
    Q_PROPERTY(bool transferring READ active NOTIFY previewChanged)
    Q_PROPERTY(bool installing READ locked NOTIFY previewChanged)
    Q_PROPERTY(int progress MEMBER received NOTIFY previewChanged)
    Q_PROPERTY(QString version READ offered CONSTANT)
    Q_PROPERTY(QString notes READ details CONSTANT)
    Q_PROPERTY(bool canInstall READ supported CONSTANT)
public:
    using Updates::Updates;
    QString current;
    QString message;
    QString problem;
    int received = 0;
    bool active() const { return !current.isEmpty(); }
    bool locked() const { return active() && current != "Downloading"; }
    QString offered() const { return "9.0.0"; }
    QString details() const { return "- Короткое описание"; }
    bool supported() const { return true; }
signals:
    void previewChanged();
};

// Own the QML engine for one isolated session. Reuse the profile to test reopening.
struct NavigationSession {
    Pages *pages = new Pages;
    Reader reader;
    ReleaseNetwork network;
    Updates updates;
    QQmlApplicationEngine engine;
    QQuickWindow *window = nullptr;

    explicit NavigationSession(const QString &path) : reader(path, pages), updates(path, &network) {
        network.body = R"({"draft":false,"prerelease":false,"tag_name":"v1.0.0"})";
        reader.setLanguage(1);
        reader.setTheme(0);
        installLocalization(reader, engine);
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
    }
};

class Ui : public QObject {
    Q_OBJECT
    static QQuickItem *visualChild(QQuickItem *root, const QString &name) {
        if (root->objectName() == name)
            return root;
        for (auto child : root->childItems())
            if (auto found = visualChild(child, name))
                return found;
        return nullptr;
    }
private slots:
#ifdef Q_OS_MACOS
    void dockMenu() {
        QTemporaryDir dir;
        Pages pages;
        Reader reader(dir.path(), &pages);
        reader.setLanguage(1);
        QQmlEngine engine;
        installLocalization(reader, engine);
        RecentBooks recents(reader);
        const auto &menu = recents.dockMenu();
        QVERIFY(menu.actions().isEmpty());
        const auto path = dir.filePath("Книга & атлас.djvu");
        QVERIFY(QFile::copy(QFINDTESTDATA("single.djvu"), path));
        reader.open(QUrl::fromLocalFile(path));
        QTRY_VERIFY(!reader.busy);
        QCOMPARE(menu.actions().size(), 2);
        QVERIFY(!menu.actions().first()->isEnabled());
        QCOMPARE(menu.actions().first()->text(), QStringLiteral("Недавние книги"));
        reader.setLanguage(2);
        QCOMPARE(menu.actions().first()->text(), QStringLiteral("Recent Books"));
        reader.setLanguage(1);
        QCOMPARE(menu.actions().first()->text(), QStringLiteral("Недавние книги"));
        QCOMPARE(menu.actions().last()->text(), QString("Книга && атлас.djvu"));
        reader.back();
        reader.forget(path);
        QVERIFY(menu.actions().isEmpty());
        reader.undoForget();
        QCOMPARE(menu.actions().size(), 2);

        struct FileObserver final : QObject {
            QUrl opened;
            bool eventFilter(QObject *, QEvent *event) override {
                if (event->type() != QEvent::FileOpen)
                    return false;
                opened = static_cast<QFileOpenEvent *>(event)->url();
                return true;
            }
        } observer;
        QCoreApplication::instance()->installEventFilter(&observer);
        menu.actions().last()->trigger();
        QTRY_COMPARE(observer.opened, QUrl::fromLocalFile(path));

        reader.setSystemRecentEnabled(false);
        QVERIFY(menu.actions().isEmpty());
        QCOMPARE(reader.recent().size(), 1);
        reader.setLanguage(2);
        QVERIFY(menu.actions().isEmpty());
        const auto other = dir.filePath("Second.djvu");
        QVERIFY(QFile::copy(QFINDTESTDATA("single.djvu"), other));
        reader.open(QUrl::fromLocalFile(other));
        QTRY_VERIFY(!reader.busy);
        reader.back();
        QCOMPARE(reader.recent().size(), 2);
        QVERIFY(menu.actions().isEmpty());
        reader.setSystemRecentEnabled(true);
        QCOMPARE(menu.actions().size(), 3);
        const auto firstTitle = menu.actions().at(1)->text();
        reader.openPrivate(QUrl::fromLocalFile(path));
        QTRY_VERIFY(!reader.busy);
        QVERIFY(reader.isPrivate());
        QCOMPARE(menu.actions().size(), 3);
        QCOMPARE(menu.actions().at(1)->text(), firstTitle);
        reader.back();
        QVERIFY(reader.clearHistory());
        QVERIFY(menu.actions().isEmpty());
    }
#endif
    void geometry() {
        const QMargins borders(5, 30, 5, 5);
        const QSize minimum(480, 500);
        QCOMPARE(WindowState::fit({80, 40, 700, 600}, {-1600, 25, 1600, 950}, borders, minimum),
                 QRect(-1515, 95, 700, 600));
        QCOMPARE(WindowState::fit({1800, 410, 1700, 920}, {0, 25, 1280, 800}, borders, minimum),
                 QRect(5, 55, 1270, 765));
        QCOMPARE(WindowState::fit({-300, -400, 200, 300}, {0, 0, 900, 700}, borders, minimum),
                 QRect(5, 30, 480, 500));
        QCOMPARE(WindowState::fit({0, 0, 960, 740}, {0, 0, 910, 485}, borders, minimum),
                 QRect(5, 30, 900, 450));
        const QList<WindowState::Display> displays = {{"LCD", {0, 0}}, {"LCD", {-1600, 0}}};
        QCOMPARE(WindowState::choose(displays, {"LCD", {-1600, 0}}), 1);
        QCOMPARE(WindowState::choose(displays, {"LCD", {1500, 0}}), 0);
        QCOMPARE(WindowState::choose(displays, {"removed", {0, 0}}), -1);
        QTemporaryDir dir;
        {
            QWindow w;
            new WindowState(&w, dir.path());
            w.show();
            w.resize(540, 510);
            QTRY_COMPARE(w.size(), QSize(540, 510));
            QTRY_COMPARE(QSettings(dir.filePath("session.ini"), QSettings::IniFormat)
                             .value("window/normal")
                             .toRect()
                             .size(),
                         w.size());
            w.showFullScreen();
            QTRY_COMPARE(w.windowState(), Qt::WindowFullScreen);
            QCOMPARE(QSettings(dir.filePath("session.ini"), QSettings::IniFormat)
                         .value("window/normal")
                         .toRect()
                         .size(),
                     QSize(540, 510));
            w.hide();
        }
        QWindow next;
        new WindowState(&next, dir.path());
        QCOMPARE(next.size(), QSize(540, 510));
#ifdef Q_OS_MACOS
        next.show();
        QVERIFY(next.close());
        next.resize(320, 300);
        emit qGuiApp->applicationStateChanged(Qt::ApplicationActive);
        QTRY_COMPARE(next.size(), QSize(540, 510));
#endif
    }
    void historyAcrossWindows() {
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        Pages otherPages;
        Reader other(dir.path(), &otherPages);
        ReleaseNetwork network;
        Updates updates(dir.path(), &network);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QTRY_VERIFY(window->isActive());
        auto recent = window->findChild<QObject *>("recentMenu");
        auto message = window->findChild<QObject *>("readerMessage");
        QVERIFY(recent && message);
        auto first = [&] { return visualChild(window->contentItem(), "recent0"); };
        const auto url = QUrl::fromLocalFile(QFINDTESTDATA("single.djvu"));
        QWindow second;
        second.show();
        second.requestActivate();
        QTRY_VERIFY(!window->isActive());
        other.open(url);
        QTRY_VERIFY(!other.busy);
        window->requestActivate();
        QTRY_VERIFY(window->isActive());
        QTRY_VERIFY(first());
        QTRY_COMPARE(recent->property("count").toInt(), 1);

        second.requestActivate();
        QTRY_VERIFY(!window->isActive());
        other.setSystemRecentEnabled(false);
        window->requestActivate();
        QTRY_VERIFY(window->isActive());
        QTRY_VERIFY(!reader.systemRecentEnabled);
        QVERIFY(first());

        second.requestActivate();
        QTRY_VERIFY(!window->isActive());
        QVERIFY(other.clearHistory());
        window->requestActivate();
        QTRY_VERIFY(window->isActive());
        QTRY_VERIFY(!first());
        QTRY_COMPARE(recent->property("count").toInt(), 0);

        reader.open(url);
        QTRY_VERIFY(!reader.busy && !reader.book.isEmpty());
        for (int attempt = 0; attempt < 2; ++attempt) {
            reader.open(QUrl::fromLocalFile(dir.filePath("missing.djvu")));
            QTRY_VERIFY(message->property("visible").toBool());
            QVERIFY(QMetaObject::invokeMethod(message, "reject"));
            QTRY_VERIFY(!message->property("visible").toBool());
            reader.setSystemRecentEnabled(!reader.systemRecentEnabled);
            QVERIFY(!message->property("visible").toBool());
        }
    }
    void privacyAndReload() {
        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        reader.setLanguage(1);
        reader.setTheme(0);
        ReleaseNetwork network;
        network.status = 0;
        Updates updates(dir.path(), &network);
        QQmlApplicationEngine engine;
        installLocalization(reader, engine);
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        auto panel = window->findChild<QObject *>("settingsPanel");
        QVERIFY(panel);
        auto visible = [panel] { return panel->property("visible").toBool(); };
        auto item = [window](const QString &name) { return visualChild(window->contentItem(), name); };
        auto click = [&](const QString &name) {
            QTRY_VERIFY2(item(name) && item(name)->isVisible(), qPrintable(name));
            auto target = item(name);
            // Popup and tab transitions schedule layout for the next frame.
            QSignalSpy frame(window, &QQuickWindow::frameSwapped);
            window->update();
            QTRY_VERIFY(!frame.isEmpty());
            auto center = [target] { return target->mapToScene(target->boundingRect().center()).toPoint(); };
            QTRY_VERIFY(QRect(QPoint(), window->size()).contains(center()));
            QTest::mouseClick(window, Qt::LeftButton, {}, center());
        };
        auto capture = [&](const QString &name) {
            QTest::qWait(150);
            if (qEnvironmentVariableIsSet("READER_SCREENSHOTS"))
                window->grabWindow().save(name + ".png");
        };
        QTRY_VERIFY(window->isActive());
        auto picker = window->findChild<QObject *>("filePicker");
        auto commands = window->property("commands").value<QObject *>();
        QVERIFY(picker && commands);
        auto action = commands->property("openPrivate").value<QObject *>();
        QVERIFY(action);
        QVERIFY(QMetaObject::invokeMethod(action, "trigger"));
        QTRY_VERIFY(picker->property("visible").toBool());
        QVERIFY(picker->property("withoutHistory").toBool());
        QVERIFY(QMetaObject::invokeMethod(picker, "reject"));
        QTRY_VERIFY(!picker->property("withoutHistory").toBool());
        window->requestActivate();
        QTRY_VERIFY(window->isActive());
        const auto path = dir.filePath("test.djvu");
        QVERIFY(QFile::copy(QFINDTESTDATA("book.djvu"), path));
        const auto url = QUrl::fromLocalFile(path);
        QVERIFY(
            QMetaObject::invokeMethod(window, "openSelection", Q_ARG(QVariant, url), Q_ARG(QVariant, true)));
        QTRY_VERIFY(commands->property("reading").toBool());
        QVERIFY(reader.isPrivate());
        QVERIFY(reader.recent().isEmpty());
        QVERIFY(QMetaObject::invokeMethod(window, "openBook", Q_ARG(QVariant, url)));
        QTRY_VERIFY(commands->property("reading").toBool());
        QVERIFY(!reader.isPrivate());
        QCOMPARE(reader.recent().size(), 1);
        auto reload = window->findChild<QObject *>("reloadPanel");
        QVERIFY(reload);
        auto modify = [&] {
            QSaveFile file(path);
            QFile src(QFINDTESTDATA("book.djvu"));
            QVERIFY(src.open(QIODevice::ReadOnly));
            QVERIFY(file.open(QIODevice::WriteOnly));
            QCOMPARE(file.write(src.readAll()), src.size());
            QVERIFY(file.commit());
        };
        int serial = reader.book["serial"].toInt();
        for (int language : {1, 2}) {
            reader.setLanguage(language);
            const auto tab = language == 1 ? "choiceПриватность и история" : "choicePrivacy & History";
            for (int theme : {0, 1}) {
                const auto suffix = QString("-%1-%2").arg(language).arg(theme);
                reader.setTheme(theme);
                window->resize(theme ? QSize(480, 500) : QSize(960, 740));
                QTRY_COMPARE(window->contentItem()->width(), window->width());
                QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
                QTRY_VERIFY(visible());
                click(tab);
                capture("privacy" + suffix);
                QVERIFY(panel->property("privacy").toBool());
#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
                click("systemRecentSwitch");
                QTRY_VERIFY(!reader.systemRecentEnabled);
                click("systemRecentSwitch");
                QTRY_VERIFY(reader.systemRecentEnabled);
#else
                QVERIFY(!item("systemRecentSwitch") || !item("systemRecentSwitch")->isVisible());
#endif
                click("clearHistory");
                capture("clear" + suffix);
                click("cancelClearHistory");
                QCOMPARE(reader.recent().size(), 1);
                QTest::keyClick(window, Qt::Key_Escape);
                QTRY_VERIFY(!visible());
                modify();
                QTRY_VERIFY(reload->property("visible").toBool());
                capture("reload" + suffix);
                if (theme == 0) {
                    click("keepDocument");
                    QTRY_VERIFY(!reader.hasFileChanged());
                    QCOMPARE(reader.book["serial"].toInt(), serial);
                } else {
                    click("reloadDocument");
                    QTRY_VERIFY(reader.book["serial"].toInt() > serial);
                    serial = reader.book["serial"].toInt();
                }
                QTRY_VERIFY(commands->property("reading").toBool());
            }
        }
        QCOMPARE(action->property("text").toString(), QStringLiteral("Open Without Saving History…"));
        QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
        QTRY_VERIFY(visible());
        click("choicePrivacy & History");
        click("clearHistory");
        click("confirmClearHistory");
        QTRY_VERIFY(reader.recent().isEmpty());
        QVERIFY(QFileInfo::exists(path));
        QVERIFY(reader.isPrivate());
    }
    void preferences() {
        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        reader.setLanguage(1);
        reader.setTheme(0);
        ReleaseNetwork network;
        network.status = 0;
        Updates updates(dir.path(), &network);
        QQmlApplicationEngine engine;
        installLocalization(reader, engine);
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        auto panel = window->findChild<QObject *>("settingsPanel");
        QVERIFY(panel);
        auto visible = [panel] { return panel->property("visible").toBool(); };
        auto item = [window](const QString &name) { return visualChild(window->contentItem(), name); };
        auto click = [&](const QString &name) {
            QTRY_VERIFY2(item(name) && item(name)->isVisible(), qPrintable(name));
            auto target = item(name);
            QTest::mouseClick(window, Qt::LeftButton, {},
                              target->mapToScene(target->boundingRect().center()).toPoint());
        };
        auto capture = [&](const QString &name) {
            QTest::qWait(150);
            if (qEnvironmentVariableIsSet("READER_SCREENSHOTS"))
                window->grabWindow().save(name + ".png");
        };
        QTRY_VERIFY(window->isActive());
        QTest::keyClick(window, Qt::Key_Comma, Qt::ControlModifier);
        QTRY_VERIFY(visible());
        QVERIFY(window->property("blocked").toBool());
        capture("preferences-light");
        click("choiceТёмная");
        QTRY_COMPARE(reader.theme, 1);
        click("choiceОткрыть библиотеку");
        QTRY_VERIFY(reader.startInLibrary);
        capture("preferences-dark");
        click("choiceEnglish");
        QTRY_COMPARE(reader.language, 2);
        QTRY_VERIFY(item("choiceResume reading"));
        capture("preferences-en");
        QVERIFY(!item("settingsUpdates"));
        if (qEnvironmentVariableIsSet("READER_SCREENSHOTS")) {
            reader.setTheme(0);
            capture("preferences-en-light");
            reader.setTheme(1);
        }
        QVERIFY(visible());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!visible());
        reader.open(QUrl::fromLocalFile(QFINDTESTDATA("book.djvu")));
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(window->property("applicationMenuEnabled").toBool());
        const auto book = reader.book;
        QVERIFY(!book.isEmpty());
        auto info = window->findChild<QObject *>("bookInfo");
        QVERIFY(info);
        auto count = [info](int n) {
            QString result;
            QMetaObject::invokeMethod(info, "pageCount", Q_RETURN_ARG(QString, result), Q_ARG(int, n));
            return result;
        };
        QCOMPARE(count(1), QStringLiteral("1 page"));
        QCOMPARE(count(21), QStringLiteral("21 pages"));
        auto viewer = window->findChild<QQuickItem *>("viewer");
        auto layer = window->findChild<QQuickItem *>("documentLayer");
        auto pageChoice = window->findChild<QQuickItem *>("pageTheme");
        QVERIFY(viewer && layer && pageChoice);
        QVERIFY(viewer->setProperty("pageTheme", 2));
        QTRY_COMPARE(pageChoice->property("displayText").toString(), QStringLiteral("Dark"));
        QVERIFY(viewer->setProperty("documentLayer", 2));
        QTRY_COMPARE(layer->property("displayText").toString(), QStringLiteral("Foreground"));
        QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
        QTRY_VERIFY(visible());
        window->resize(480, 510);
        capture("preferences-narrow");
        QVERIFY(panel->property("compact").toBool());
        QVERIFY(item("choiceResume reading")->y() < item("choiceOpen library")->y());
        click("choiceРусский");
        QTRY_COMPARE(reader.language, 1);
        QTRY_VERIFY(item("choiceПродолжить чтение"));
        QCOMPARE(reader.book, book);
        QCOMPARE(layer->property("currentIndex").toInt(), 2);
        QCOMPARE(layer->property("displayText").toString(), QStringLiteral("Передний план"));
        QCOMPARE(pageChoice->property("displayText").toString(), QStringLiteral("Тёмная"));
        QCOMPARE(count(11), QStringLiteral("11 страниц"));
        QCOMPARE(count(21), QStringLiteral("21 страница"));
        QCOMPARE(count(23), QStringLiteral("23 страницы"));
        click("choiceEnglish");
        QTRY_COMPARE(reader.language, 2);
        QCOMPARE(layer->property("displayText").toString(), QStringLiteral("Foreground"));
        QCOMPARE(pageChoice->property("displayText").toString(), QStringLiteral("Dark"));
        QCOMPARE(viewer->property("documentLayer").toInt(), 2);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!visible());
        QCOMPARE(network.requests, 0);
        auto check = window->findChild<QObject *>("checkUpdatesAction");
        QVERIFY(check);
        QCOMPARE(check->property("text").toString(), QStringLiteral("Check for Updates…"));
        QVERIFY(QMetaObject::invokeMethod(check, "trigger"));
        QTRY_VERIFY(window->property("updatePanelVisible").toBool());
        QTRY_COMPARE(network.requests, 1);
        QTRY_VERIFY(updates.error().startsWith("Could not reach GitHub"));
        click("closeUpdates");
        QTRY_VERIFY(!window->property("updatePanelVisible").toBool());
        reader.setLanguage(1);
        QVERIFY(updates.error().isEmpty());
        QCOMPARE(network.requests, 1);
    }
    void cachedReleaseNotes() {
        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        reader.setLanguage(1);
        ReleaseNetwork network;
        network.body =
            QJsonDocument(QJsonObject{{"draft", false},
                                      {"prerelease", false},
                                      {"tag_name", "v9.0.0"},
                                      {"body", "- Изменения\n## Скачать\nlinks\n## What's new\n- Changes"}})
                .toJson();
        Updates updates(dir.path(), &network);
        QQmlApplicationEngine engine;
        installLocalization(reader, engine);
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        updates.startup();
        auto note = [&]() {
            auto entry = visualChild(window->contentItem(), "noteEntry");
            return entry ? entry->property("modelData").toString() : QString();
        };
        QTRY_COMPARE(note(), QStringLiteral("- Изменения"));
        reader.setLanguage(2);
        QTRY_COMPARE(note(), QStringLiteral("- Changes"));
        reader.setLanguage(1);
        QTRY_COMPARE(note(), QStringLiteral("- Изменения"));
        QCOMPARE(network.requests, 1);
        const auto boundary = "\n## " + QCoreApplication::applicationVersion().toUtf8() + " — Installed";
        network.russianHistory = "## 9.0.0 — Новое\n- Новости\n## 8.0.0 — Старое\n- Исправления" + boundary;
        network.englishHistory = "## 9.0.0 — New\n- News\n## 8.0.0 — Old\n- Fixes" + boundary;
        updates.check();
        QTRY_COMPARE(note(), QStringLiteral("## 9.0.0 — Новое"));
        reader.setLanguage(2);
        QTRY_COMPARE(note(), QStringLiteral("## 9.0.0 — New"));
        reader.setLanguage(1);
        QTRY_COMPARE(note(), QStringLiteral("## 9.0.0 — Новое"));
        QCOMPARE(network.requests, 2);
        QCOMPARE(network.historyRequests.size(), 4);
    }
    void navigation() {
        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        ReleaseNetwork network;
        network.body = R"({"draft":false,"prerelease":false,"tag_name":"v1.0.0"})";
        Updates updates(dir.path(), &network);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        reader.setTheme(0);
        window->resize(1024, 740);
        auto item = [window](const QString &name) { return visualChild(window->contentItem(), name); };
        reader.open(QUrl::fromLocalFile(QFINDTESTDATA("book.djvu")));
        QTRY_VERIFY(item("viewer") && item("viewer")->property("ready").toBool());
        auto v = item("viewer");
        auto number = item("pageNumber");
        QVERIFY(number);
        auto enter = [&](const QString &text) {
            number->forceActiveFocus();
            number->setProperty("text", text);
            QTest::keyClick(window, Qt::Key_Return);
        };
        QVERIFY(QMetaObject::invokeMethod(v, "magnify", Q_ARG(QVariant, 1.75)));
        QVERIFY(QMetaObject::invokeMethod(v, "jump", Q_ARG(QVariant, 0), Q_ARG(QVariant, .2),
                                          Q_ARG(QVariant, .4)));
        const auto scroll = item("scroll");
        QVERIFY(scroll);
        const auto x = scroll->property("contentX").toReal();
        const auto y = scroll->property("contentY").toReal();
        enter("100%");
        QTRY_COMPARE(v->property("page").toInt(), 2);
        QVERIFY(QMetaObject::invokeMethod(v, "magnify", Q_ARG(QVariant, 1.0)));
        QTest::mouseClick(window, Qt::BackButton, {}, QPoint(520, 305));
        QTRY_COMPARE(v->property("page").toInt(), 0);
        QCOMPARE(v->property("effectiveZoom").toReal(), 1.75);
        QVERIFY(qAbs(scroll->property("contentY").toReal() - y) < 1);
        QVERIFY(qAbs(scroll->property("contentX").toReal() - x) < 1);
        QTest::mouseClick(window, Qt::ForwardButton, {}, QPoint(520, 305));
        QTRY_COMPARE(v->property("page").toInt(), 2);
        enter("0%");
        QCOMPARE(v->property("page").toInt(), 0);
        enter("101%");
        QVERIFY(number->property("invalid").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_COMPARE(number->property("text").toString(), "1");
        enter("2");
        QCOMPARE(v->property("page").toInt(), 1);
        QVERIFY(QMetaObject::invokeMethod(v, "visit", Q_ARG(QVariant, 0), Q_ARG(QVariant, true)));
        auto undo = item("returnPage");
        QVERIFY(undo && undo->isVisible());
        QTest::mouseClick(window, Qt::LeftButton, {}, undo->mapToScene({12, 12}).toPoint());
        QCOMPARE(v->property("page").toInt(), 1);
        QVERIFY(!undo->isVisible());
        // Navigation overlays both toolbars without changing the viewport.
        window->resize(960, 740);
        QTRY_COMPARE(scroll->width(), 960.);
        QTRY_COMPARE(scroll->height(), 634.);
        QVERIFY(QMetaObject::invokeMethod(v, "configure", Q_ARG(QVariant, 1), Q_ARG(QVariant, 1),
                                          Q_ARG(QVariant, 1.25)));
        QVERIFY(QMetaObject::invokeMethod(v, "jump", Q_ARG(QVariant, 0), Q_ARG(QVariant, .65),
                                          Q_ARG(QVariant, .3)));
        const auto initialY = scroll->property("contentY").toReal();
        QVERIFY(initialY > 1);
        const auto initialWidth = v->property("sheetWidth");
        const auto initialX = scroll->property("contentX").toReal();
        auto nav = window->findChild<QObject *>("drawer");
        QVERIFY(nav);
        QVERIFY(QMetaObject::invokeMethod(v, "navigate"));
        QTRY_VERIFY(nav->property("opened").toBool());
        QCOMPARE(nav->property("y").toReal(), 0.);
        QCOMPARE(nav->property("height").toReal(), v->height());
        QCOMPARE(scroll->width(), v->width());
        QCOMPARE(v->property("sheetWidth"), initialWidth);
        QVERIFY(qAbs(scroll->property("contentX").toReal() - initialX) < 1);
        QCOMPARE(scroll->property("contentY").toReal(), initialY);
        QTest::mouseClick(window, Qt::LeftButton, {}, QPoint(520, 305));
        QTRY_VERIFY(!nav->property("visible").toBool());
        QTRY_VERIFY(qAbs(scroll->property("contentY").toReal() - initialY) < 1);
        QCOMPARE(v->property("sheetWidth"), initialWidth);
        QVERIFY(qAbs(scroll->property("contentX").toReal() - initialX) < 1);
        QTest::keyClick(window, Qt::Key_F, Qt::ControlModifier);
        QTRY_VERIFY(item("searchField") && item("searchField")->hasActiveFocus());
        QTest::keyClick(window, Qt::Key_A);
        QTRY_COMPARE(reader.searchState(), "noText");
        QTRY_VERIFY(item("showThumbnails") && item("showThumbnails")->isVisible());
        QTest::mouseClick(window, Qt::LeftButton, {}, item("showThumbnails")->mapToScene({20, 15}).toPoint());
        QVERIFY(
            QMetaObject::invokeMethod(v, "jump", Q_ARG(QVariant, 2), Q_ARG(QVariant, 0), Q_ARG(QVariant, 0)));
        auto grid = item("thumbnails");
        QVERIFY(grid);
        QCOMPARE(grid->property("columns").toInt(), 2);
        auto selector = item("thumbnailColumns");
        QTRY_VERIFY(selector && selector->isVisible());
        for (int columns : {3, 1, 2}) {
            auto button = visualChild(selector, "choice" + QString::number(columns));
            QVERIFY(button && button->isVisible());
            QTest::mouseClick(window, Qt::LeftButton, {}, button->mapToScene({12, 12}).toPoint());
            QTRY_COMPARE(grid->property("columns").toInt(), columns);
            auto inView = [&](int page) {
                auto border = item("thumbnailFrame" + QString::number(page));
                return border && border->isVisible() &&
                       grid->boundingRect().contains(border->mapRectToItem(grid, border->boundingRect()));
            };
            QTRY_VERIFY(inView(2));
            if (columns == 2) { // Check the rightmost thumbnail as well.
                QVERIFY(QMetaObject::invokeMethod(v, "jump", Q_ARG(QVariant, 1), Q_ARG(QVariant, 0),
                                                  Q_ARG(QVariant, 0)));
                QTRY_VERIFY(inView(1));
                continue;
            }
            QCOMPARE(v->property("page").toInt(), 2);
        }
        QMetaObject::invokeMethod(window, "leave");
        const QString path = dir.filePath("text.djvu");
        QVERIFY(writeTextFixture(QFINDTESTDATA("single.djvu"), path));
        reader.open(QUrl::fromLocalFile(path));
        QTRY_VERIFY(!reader.busy && item("viewer") && item("viewer")->property("ready").toBool());
        v = item("viewer");
        QVERIFY(!v->property("canGoBack").toBool());
        QVERIFY(QMetaObject::invokeMethod(v, "openSearch"));
        auto drawer = window->findChild<QObject *>("drawer");
        QVERIFY(drawer);
        QTRY_VERIFY(drawer->property("opened").toBool());
        auto field = item("searchField");
        QVERIFY(field && field->hasActiveFocus());
        field->setProperty("text", "кот");
        QVERIFY(QMetaObject::invokeMethod(field, "textEdited"));
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(reader.matches().size(), 4);
        QTRY_COMPARE(v->property("activeHit").toInt(), 0);
        QVERIFY(item("highlightNotice") && !item("highlightNotice")->isVisible());
        QTRY_VERIFY(item("match0"));
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(v->property("activeHit").toInt(), 1);
        if (qEnvironmentVariableIsSet("READER_SCREENSHOTS")) {
            QTest::qWait(400);
            window->grabWindow().save("search.png");
        }

        QMetaObject::invokeMethod(window, "leave");
        const auto plain = dir.filePath("page-only.djvu");
        QVERIFY(writeTextFixture(QFINDTESTDATA("single.djvu"), plain, false));
        for (int session = 0; session < 2; ++session) {
            reader.open(QUrl::fromLocalFile(plain));
            QTRY_VERIFY(!reader.busy && item("viewer") && item("viewer")->property("ready").toBool());
            auto notice = item("highlightNotice");
            QVERIFY(notice && !notice->isVisible());
            reader.search("кот", false, false);
            QTRY_COMPARE(reader.matches().size(), 4);
            QVERIFY(!notice->isVisible());
            QVERIFY(QMetaObject::invokeMethod(item("viewer"), "visitMatch", Q_ARG(QVariant, 0)));
            QVERIFY(notice->isVisible());
            QVERIFY(notice->property("passive").toBool());
            if (!session) {
                QElapsedTimer elapsed;
                elapsed.start();
                QVERIFY(QMetaObject::invokeMethod(item("viewer"), "visitMatch", Q_ARG(QVariant, 1)));
                QVERIFY(notice->isVisible());
                QTRY_VERIFY_WITH_TIMEOUT(!notice->isVisible(), 6000);
                QVERIFY(elapsed.elapsed() >= 3800);
                reader.search("Белый", false, false);
                QTRY_COMPARE(reader.matches().size(), 1);
                QVERIFY(QMetaObject::invokeMethod(item("viewer"), "visitMatch", Q_ARG(QVariant, 0)));
                QVERIFY(!notice->isVisible());
            }
            QMetaObject::invokeMethod(window, "leave");
        }
    }
    void tabControls() {
        QTemporaryDir dir;
        NavigationSession session(dir.path());
        auto &reader = session.reader;
        auto window = session.window;
        QVERIFY(window);
        window->resize(1024, 740);
        auto item = [window](const QString &name) { return visualChild(window->contentItem(), name); };
        auto ready = [&](int index) {
            return !reader.busy && reader.property("activeTab").toInt() == index && item("viewer") &&
                   window->property("activeViewer").value<QObject *>() == item("viewer") &&
                   item("viewer")->property("ready").toBool();
        };
        reader.open(QUrl::fromLocalFile(QFINDTESTDATA("book.djvu")));
        QTRY_VERIFY(ready(0));
        QVERIFY(!item("bookTabs") || !item("bookTabs")->isVisible());
        QTest::keyClick(window, Qt::Key_Equal, Qt::ControlModifier);
        const auto scale = item("viewer")->property("zoom").toDouble();
        QVERIFY(scale > 1.);
        auto page = item("pageNumber");
        QVERIFY(page);
        page->forceActiveFocus();
        page->setProperty("text", "3");
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_VERIFY(item("viewer")->property("canGoBack").toBool());
        QTest::keyClick(window, Qt::Key_2, Qt::ControlModifier);
        QCOMPARE(item("viewer")->property("zoom").toDouble(), scale);
        reader.open(QUrl::fromLocalFile(QFINDTESTDATA("single.djvu")));
        QTRY_VERIFY(ready(1));
        QVERIFY(!item("viewer")->property("canGoBack").toBool());
        QTRY_VERIFY(item("bookTabs") && item("bookTabs")->isVisible());
        auto bounds = [&](const QString &name) {
            auto control = item(name);
            return control && control->isVisible() ? control->mapRectToScene(control->boundingRect())
                                                   : QRectF();
        };
        QTRY_VERIFY(!bounds("closeTab0").isEmpty() && !bounds("bookTab0").isEmpty());
        // The last pixel of the name selects the tab. Dragging out of its close button cancels the click.
        const auto name = bounds("bookTab0");
        const QPoint end(qCeil(name.right()) - 1, qRound(name.center().y()));
        QTest::mouseClick(window, Qt::LeftButton, {}, end);
        QTRY_VERIFY(ready(0));
        QVERIFY(item("viewer")->property("canGoBack").toBool());
        QCOMPARE(item("viewer")->property("page").toInt(), 2);
        QCOMPARE(item("viewer")->property("zoom").toDouble(), scale);
        QTRY_VERIFY(!bounds("closeTab0").isEmpty());
        const auto close = bounds("closeTab0").center().toPoint();
        QTest::mousePress(window, Qt::LeftButton, {}, close);
        QTest::mouseMove(window, {280, 300});
        QTest::mouseRelease(window, Qt::LeftButton, {}, {280, 300});
        QCOMPARE(reader.property("tabs").toList().size(), 2);
#ifdef Q_OS_MACOS
        const auto cycle = Qt::MetaModifier;
#else
        const auto cycle = Qt::ControlModifier;
#endif
        QTest::keyClick(window, Qt::Key_Tab, cycle);
        QTRY_VERIFY(ready(1));
        QTest::keyClick(window, Qt::Key_Tab, cycle | Qt::ShiftModifier);
        QTRY_VERIFY(ready(0));
        for (const int width : {799, 800, 480}) {
            window->resize(width, 500);
            QTRY_COMPARE(item("viewer")->width(), qreal(width));
            QTRY_COMPARE(item("bookTabs")->property("separate").toBool(), width < 800);
            QSignalSpy frame(window, &QQuickWindow::frameSwapped);
            window->update();
            QTRY_VERIFY(!frame.isEmpty());
            QTRY_VERIFY(!bounds("closeTab1").isEmpty() && bounds("closeTab1").right() <= width);
        }
        const auto button = bounds("closeTab1");
        QTest::mouseClick(window, Qt::LeftButton, {}, {qCeil(button.left()), qRound(button.center().y())});
        QTRY_COMPARE(reader.property("tabs").toList().size(), 1);
        QTRY_VERIFY(ready(0));
        QVERIFY(!item("bookTabs") || !item("bookTabs")->isVisible());
        QTest::keyClick(window, Qt::Key_W, Qt::ControlModifier);
        QTRY_VERIFY(reader.book.isEmpty() && reader.property("tabs").toList().isEmpty());
        QVERIFY(window->isVisible());
        QCOMPARE(reader.recent().size(), 2);
    }

    void tabOverflow() {
        QTemporaryDir dir;
        NavigationSession session(dir.path());
        auto window = session.window;
        QVERIFY(window);
        window->resize(480, 500);
        auto &reader = session.reader;
        reader.setLanguage(2);
        reader.setTheme(1);
        QList<QUrl> urls;
        for (int i = 1; i <= 9; ++i) {
            const auto path = dir.filePath(QString("История географических открытий. Том %1.djvu").arg(i));
            QVERIFY(QFile::copy(QFINDTESTDATA("single.djvu"), path));
            urls.append(QUrl::fromLocalFile(path));
        }
        reader.openFiles(urls);
        auto item = [window](const QString &name) { return visualChild(window->contentItem(), name); };
        auto visible = [&](int index) {
            auto tab = item(QString("bookTab%1").arg(index));
            return !reader.busy && reader.book.value("url").toUrl() == urls[index] && tab &&
                   tab->isVisible() &&
                   window->contentItem()->boundingRect().contains(tab->mapRectToScene(tab->boundingRect()));
        };
        QTRY_VERIFY_WITH_TIMEOUT(visible(8), 15000);
        QTRY_VERIFY(item("allTabsButton") && item("allTabsButton")->isVisible());
        auto button = item("allTabsButton");
        QTest::mouseClick(window, Qt::LeftButton, {},
                          button->mapToScene(button->boundingRect().center()).toPoint());
        QTRY_VERIFY(item("allTabsList") && item("allTabsList")->hasActiveFocus());
        auto list = item("allTabsList");
        QTest::keyClick(window, Qt::Key_Home);
        QTRY_COMPARE(list->property("currentIndex").toInt(), 0);
        QTRY_VERIFY(!list->property("moving").toBool());
        QTRY_VERIFY(
            item("listedTab0") && item("listedTab0")->isVisible() &&
            list->mapRectToScene(list->boundingRect())
                .contains(item("listedTab0")->mapToScene(item("listedTab0")->boundingRect().center())));
        auto first = item("listedTab0");
        QTest::mouseClick(window, Qt::LeftButton, {},
                          first->mapToScene(first->boundingRect().center()).toPoint());
        QTRY_VERIFY(visible(0));
        for (int index : {1, 2, 3, 4, 5, 6, 7, 8, 0}) {
            QTest::keyClick(window, Qt::Key(Qt::Key_1 + index), Qt::ControlModifier);
            QTRY_VERIFY(visible(index));
        }
        window->resize(1100, 740);
        QTRY_COMPARE(item("viewer")->width(), 1100.);
        QTRY_VERIFY(visible(0));
        QTest::keyClick(window, Qt::Key_T, Qt::ControlModifier);
        QTRY_VERIFY(reader.book.isEmpty());
        QCOMPARE(reader.property("tabs").toList().size(), 9);
    }

    void progressPreview() {
        QTemporaryDir dir;
        NavigationSession session(dir.path());
        auto window = session.window;
        QVERIFY(window);
        window->resize(480, 500);
        auto item = [window](const QString &name) { return visualChild(window->contentItem(), name); };
        session.reader.open(QUrl::fromLocalFile(QFINDTESTDATA("navigation.djvu")));
        QTRY_VERIFY(!session.reader.busy && item("viewer") && item("viewer")->property("ready").toBool());
        auto viewer = item("viewer");
        QVERIFY(QMetaObject::invokeMethod(viewer, "configure", Q_ARG(QVariant, 2), Q_ARG(QVariant, 0),
                                          Q_ARG(QVariant, 1)));
        auto slider = item("progressSlider");
        auto preview = item("progressPreview");
        QVERIFY(slider && preview);
        slider->parentItem()->ensurePolished();
        QTRY_VERIFY(slider->isVisible() && slider->width() > 40);
        auto point = [slider](qreal x) { return slider->mapToScene({x, slider->height() / 2}).toPoint(); };
        const auto first = point(2);
        const auto last = point(slider->width() - 2);
        const auto middle = point(slider->width() / 2);
        QTest::mouseMove(window, last);
        QTRY_VERIFY(preview->isVisible());
        QCOMPARE(preview->property("pageIndex").toInt(), 200);
        QVERIFY(
            window->contentItem()->boundingRect().contains(preview->mapRectToScene(preview->boundingRect())));
        QTest::mouseMove(window, first);
        QTRY_COMPARE(preview->property("pageIndex").toInt(), 0);
        QTest::mouseMove(window, {20, 100});
        QTRY_VERIFY(!preview->isVisible());
        QCOMPARE(viewer->property("page").toInt(), 0);

        auto handle = slider->property("handle").value<QQuickItem *>();
        QVERIFY(handle);
        QTest::mouseClick(window, Qt::LeftButton, {}, point(handle->x() + handle->width() - 2));
        QCOMPARE(viewer->property("page").toInt(), 0);
        QVERIFY(!viewer->property("canGoBack").toBool());

        for (bool cancel : {true, false}) {
            QTest::mousePress(window, Qt::LeftButton, {}, first);
            QTest::mouseMove(window, middle);
            QTest::mouseMove(window, last);
            QTRY_VERIFY(preview->isVisible());
            QTRY_COMPARE(preview->property("pageIndex").toInt(), 200);
            QCOMPARE(viewer->property("page").toInt(), 0);
            QVERIFY(!viewer->property("canGoBack").toBool());
            if (cancel) {
                QTest::keyClick(window, Qt::Key_Escape);
                QTRY_VERIFY(!preview->isVisible());
            }
            QTest::mouseRelease(window, Qt::LeftButton, {}, last);
            QTRY_COMPARE(viewer->property("page").toInt(), cancel ? 0 : 200);
            QTRY_COMPARE(slider->property("value").toInt(), cancel ? 0 : 200);
        }
    }
    void navigationRoutes() {
        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        NavigationSession session(dir.path());
        auto &reader = session.reader;
        auto window = session.window;
        QVERIFY(window);
        window->resize(1024, 740);
        auto item = [window](const QString &name) { return visualChild(window->contentItem(), name); };
        reader.open(QUrl::fromLocalFile(QFINDTESTDATA("navigation.djvu")));
        QTRY_VERIFY(!reader.busy && item("viewer") && item("viewer")->property("ready").toBool());
        auto v = item("viewer");
        auto scroll = item("scroll");
        auto commands = window->property("commands").value<QObject *>();
        QVERIFY(scroll && commands);
        auto enter = [&](const QString &text, int expected) {
            auto field = item("pageNumber");
            QVERIFY(field);
            field->forceActiveFocus();
            field->setProperty("text", text);
            QTest::keyClick(window, Qt::Key_Return);
            QTRY_COMPARE(item("viewer")->property("page").toInt(), expected - 1);
            QVERIFY(!field->property("invalid").toBool());
        };
        auto invalid = [&](int expected) {
            for (const auto text : {"-1%", "101%", "%"}) {
                auto field = item("pageNumber");
                QVERIFY(field);
                field->forceActiveFocus();
                field->setProperty("text", text);
                QTest::keyClick(window, Qt::Key_Return);
                QVERIFY(field->property("invalid").toBool());
                QCOMPARE(item("viewer")->property("page").toInt(), expected - 1);
                QTest::keyClick(window, Qt::Key_Escape);
            }
        };
        enter("100%", 201);
        invalid(201);
        enter("0%", 1);
        for (int n : {12, 13}) {
            enter(QString::number(n), n);
            QTRY_COMPARE(item("pageNumber")->property("text").toString(), QString("iv (%1)").arg(n));
        }
        for (int n : {51, 59, 60, 61}) {
            enter(QString::number(n), n);
            QCOMPARE(v->property("chapterRemaining").toInt(), n == 61 ? -1 : 60 - n);
        }
        auto action = [&](const char *name) {
            auto command = commands->property(name).value<QObject *>();
            QVERIFY(command && command->property("enabled").toBool());
            QVERIFY(QMetaObject::invokeMethod(command, "trigger"));
        };
        for (int mode : {1, 2, 0}) {
            QVERIFY(QMetaObject::invokeMethod(v, "configure", Q_ARG(QVariant, mode), Q_ARG(QVariant, 0),
                                              Q_ARG(QVariant, 1)));
            enter("52", 52);
            enter("75%", 151);
            action("back");
            QTRY_COMPARE(v->property("page").toInt(), 51);
#ifdef Q_OS_MACOS
            QTest::keyClick(window, Qt::Key_BracketRight, Qt::ControlModifier);
#else
            QTest::keyClick(window, Qt::Key_Right, Qt::AltModifier);
#endif
            QTRY_COMPARE(v->property("page").toInt(), 150);
        }
        QVERIFY(QMetaObject::invokeMethod(v, "magnify", Q_ARG(QVariant, 1.75)));
        QVERIFY(QMetaObject::invokeMethod(v, "jump", Q_ARG(QVariant, 51), Q_ARG(QVariant, .4),
                                          Q_ARG(QVariant, .5)));
        const auto top = scroll->property("contentY").toReal();
        const auto left = scroll->property("contentX").toReal();
        auto restored = [&] {
            QTRY_COMPARE(v->property("page").toInt(), 51);
            QCOMPARE(v->property("effectiveZoom").toReal(), 1.75);
            QVERIFY(qAbs(scroll->property("contentY").toReal() - top) < 1);
            QVERIFY(qAbs(scroll->property("contentX").toReal() - left) < 1);
        };
        // Wait for the asynchronous annotation on page 52.
        auto linkedPage = [&]() -> QQuickItem * {
            QList<QQuickItem *> pending{scroll};
            while (!pending.isEmpty()) {
                auto child = pending.takeLast();
                if (child->isVisible() && child->property("pageIndex").toInt() == 51 &&
                    !child->property("links").toList().isEmpty())
                    return child;
                pending.append(child->childItems());
            }
            return nullptr;
        };
        QTRY_VERIFY(linkedPage());
        auto sheet = linkedPage();
        const auto link = sheet->mapToScene(sheet->boundingRect().center()).toPoint();
        auto linkPreview = [v]() {
            auto card = visualChild(v, "linkPreview");
            return card && card->isVisible() ? card : nullptr;
        };
        const auto history = v->property("past").toList();
        QTest::mouseMove(window, link);
        QTRY_VERIFY(linkPreview());
        QCOMPARE(linkPreview()->property("pageIndex").toInt(), 169);
        QVERIFY(!linkPreview()->mapRectToScene(linkPreview()->boundingRect()).contains(link));
        restored();
        QCOMPARE(v->property("past").toList(), history);
        const auto footerTop = item("readingFooter")->y();
        const QPointF nearFooter(200, footerTop - linkPreview()->height());
        QVERIFY(linkPreview()->setProperty("anchorPoint", nearFooter));
        QVERIFY(linkPreview()->y() + linkPreview()->height() < nearFooter.y());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!linkPreview());
        restored();
        QTest::mouseMove(window, {20, 100});
        QTest::mouseMove(window, link);
        QTRY_VERIFY(linkPreview());
        QTest::mouseClick(window, Qt::LeftButton, {}, link);
        QTRY_COMPARE(v->property("page").toInt(), 169);
        QTRY_VERIFY(!linkPreview());
        auto undo = item("returnPage");
        QTRY_VERIFY(undo && undo->isVisible());
        QTest::mouseClick(window, Qt::LeftButton, {}, undo->mapToScene({15, 15}).toPoint());
        restored();
        action("forward");
        QTRY_COMPARE(v->property("page").toInt(), 169);
        scroll->setProperty("contentY", scroll->property("contentY").toReal() +
                                            3 * (1.5 * v->property("sheetWidth").toReal() + 12));
        QTRY_COMPARE(v->property("page").toInt(), 172);
        QTest::mouseClick(window, Qt::BackButton, {}, QPoint(520, 305));
        restored();
        QTest::mouseClick(window, Qt::ForwardButton, {}, QPoint(520, 305));
        QTRY_COMPARE(v->property("page").toInt(), 172);
        action("back");
        restored();
        enter("61", 61);
        QVERIFY(!v->property("canGoForward").toBool());
        action("back");
        restored();
        auto panel = window->findChild<QObject *>("drawer");
        QVERIFY(panel);
        for (bool search : {false, true}) {
            QVERIFY(QMetaObject::invokeMethod(v, search ? "openSearch" : "navigate"));
            QTRY_VERIFY(panel->property("opened").toBool());
            if (search) {
                auto field = item("searchField");
                QVERIFY(field);
                field->setProperty("text", "Белый кот");
                QVERIFY(QMetaObject::invokeMethod(field, "textEdited"));
                QTRY_COMPARE(reader.matches().size(), 2);
            }
            const auto target = search ? "match1" : "chapter1";
            QTRY_VERIFY(item(target) && item(target)->isVisible());
            QTest::mouseClick(window, Qt::LeftButton, {}, item(target)->mapToScene({40, 15}).toPoint());
            const int destination = search ? 169 : 60;
            QTRY_COMPARE(v->property("page").toInt(), destination);
            QTest::keyClick(window, Qt::Key_Escape);
            QTRY_VERIFY(!panel->property("visible").toBool());
            action("back");
            restored();
            action("forward");
            QTRY_COMPARE(v->property("page").toInt(), destination);
            action("back");
            restored();
        }
        QTRY_VERIFY(linkedPage());
        QVERIFY(QMetaObject::invokeMethod(window, "leave"));
        reader.open(QUrl::fromLocalFile(QFINDTESTDATA("scans.djvu")));
        QTRY_VERIFY(!reader.busy && item("viewer") && item("viewer")->property("ready").toBool());
        enter("1000", 1000);
        enter("1", 1);
        QVERIFY(QMetaObject::invokeMethod(window, "leave"));
        reader.open(QUrl::fromLocalFile(QFINDTESTDATA("single.djvu")));
        QTRY_VERIFY(!reader.busy && item("viewer") && item("viewer")->property("ready").toBool());
        for (const auto text : {"0%", "75%", "100%"})
            enter(text, 1);
        invalid(1);
    }
    void searchRegression() {
        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        NavigationSession session(dir.path());
        auto &reader = session.reader;
        auto window = session.window;
        QVERIFY(window);
        window->resize(1024, 740);
        auto item = [window](const QString &name) { return visualChild(window->contentItem(), name); };
        auto openSearch = [&] {
            QTRY_VERIFY(!reader.busy && item("viewer") && item("viewer")->property("ready").toBool());
            QTest::keyClick(window, Qt::Key_F, Qt::ControlModifier);
            QTRY_VERIFY(item("searchField") && item("searchField")->hasActiveFocus());
            auto drawer = window->findChild<QObject *>("drawer");
            QTRY_VERIFY(drawer && drawer->property("opened").toBool());
        };
        auto query = [&](const QString &text) {
            auto field = item("searchField");
            QVERIFY(field);
            field->setProperty("text", text);
            QVERIFY(QMetaObject::invokeMethod(field, "textEdited"));
            QCOMPARE(reader.searchState(), "searching");
        };
        auto click = [&](const QString &name) {
            QTRY_VERIFY(item(name) && item(name)->isVisible() && item(name)->width() > 0);
            auto button = item(name);
            QTest::mouseClick(window, Qt::LeftButton, {},
                              button->mapToScene(button->boundingRect().center()).toPoint());
        };
        auto checkCount = [&](int expected) {
            QTRY_COMPARE_WITH_TIMEOUT(reader.searchState(), "ready", 15000);
            QCOMPARE(reader.matches().size(), expected);
            QTRY_VERIFY(item("matchCount") && item("matchCount")->isVisible());
            QVERIFY(item("matchCount")->property("text").toString().endsWith(QString::number(expected)));
            QTRY_VERIFY(item("match0"));
            QCOMPARE(item("match0")->property("modelData").toMap().value("text"),
                     reader.matches().first().toMap().value("text"));
        };

        reader.open(QUrl::fromLocalFile(QFINDTESTDATA("navigation.djvu")));
        openSearch();
        auto viewer = item("viewer");
        QVERIFY(viewer);
        query("кот");
        checkCount(5);
        click("matchCase");
        checkCount(4);
        click("wholeWords");
        checkCount(3);
        click("matchCase");
        checkCount(4);
        click("wholeWords");
        checkCount(5);

        query("Белый кот");
        checkCount(2);
        click("nextMatch");
        QTRY_COMPARE(viewer->property("page").toInt(), 53);
        click("nextMatch");
        QTRY_COMPARE(viewer->property("page").toInt(), 169);
        QVERIFY(window->findChild<QObject *>("drawer")->property("opened").toBool());
        QCOMPARE(item("searchField")->property("text").toString(), QStringLiteral("Белый кот"));
        QCOMPARE(viewer->property("activeHit").toInt(), 1);
        click("previousMatch");
        QTRY_COMPARE(viewer->property("page").toInt(), 53);
        const auto boxes = reader.matches().first().toMap().value("rects").toList();
        QVERIFY(!boxes.isEmpty());
        // Check the rendered highlight rectangles against the normalized positions from the text layer.
        auto aligned = [&] {
            auto scroll = item("scroll");
            if (!scroll)
                return false;
            QList<QQuickItem *> pending{scroll};
            while (!pending.isEmpty()) {
                auto candidate = pending.takeLast();
                const auto page = candidate->property("pageIndex");
                if (!page.isValid() || page.toInt() != 53) {
                    pending.append(candidate->childItems());
                    continue;
                }
                if (!candidate->isVisible() || candidate->width() != viewer->property("sheetWidth").toReal())
                    return false;
                int found = 0;
                for (auto child : candidate->childItems()) {
                    if (!child->isVisible() || !child->property("box").isValid())
                        continue;
                    if (found >= boxes.size())
                        return false;
                    const auto rect = boxes.at(found++).toMap();
                    if (qAbs(child->x() - rect.value("x").toReal() * candidate->width()) > 1 ||
                        qAbs(child->y() - rect.value("y").toReal() * candidate->height()) > 1 ||
                        qAbs(child->width() - rect.value("width").toReal() * candidate->width()) > 1 ||
                        qAbs(child->height() - rect.value("height").toReal() * candidate->height()) > 1)
                        return false;
                }
                return found == boxes.size();
            }
            return false;
        };
        QTRY_VERIFY(aligned());
        QVERIFY(QMetaObject::invokeMethod(viewer, "magnify", Q_ARG(QVariant, 1.75)));
        QCOMPARE(viewer->property("effectiveZoom").toReal(), 1.75);
        QTRY_VERIFY(aligned());
        // A phrase wrapping from the right edge to the left cannot fit beside the drawer.
        const QVariantMap wrapped{
            {"page", 53}, {"rects", QVariantList{QRectF(.78, .3, .1, .05), QRectF(.1, .4, .15, .05)}}};
        QVERIFY(QMetaObject::invokeMethod(viewer, "revealHit", Q_ARG(QVariant, wrapped),
                                          Q_ARG(QVariant, QRectF(0, 0, 1, 1))));
        const auto start = viewer->property("searchOffset").toReal() -
                           item("scroll")->property("contentX").toReal() +
                           viewer->property("sheetWidth").toReal() * .78;
        QVERIFY(start >= viewer->property("navigationCover").toReal());
        QVERIFY(start + viewer->property("sheetWidth").toReal() * .1 <= viewer->width());
        query("лиса");
        QTRY_COMPARE_WITH_TIMEOUT(reader.searchState(), "ready", 15000);
        QVERIFY(reader.matches().isEmpty());
        QTRY_VERIFY(item("searchStatus") && item("searchStatus")->isVisible());
        QCOMPARE(viewer->property("activeHit").toInt(), -1);
        QVERIFY(QMetaObject::invokeMethod(viewer, "travel", Q_ARG(QVariant, false)));
        QCOMPARE(viewer->property("activeHit").toInt(), -1);
        QCOMPARE(viewer->property("searchOffset").toReal(), 0.);
        click("clearSearch");
        QCOMPARE(reader.searchState(), "idle");
        QVERIFY(item("searchField")->property("text").toString().isEmpty());

        query("лиса");
        query("кот");
        checkCount(5);
        query("Белый кот");
        reader.open(QUrl::fromLocalFile(QFINDTESTDATA("scans.djvu")));
        QTRY_VERIFY_WITH_TIMEOUT(
            !reader.busy && item("viewer") && item("viewer")->property("count").toInt() == 1000, 15000);
        QCOMPARE(reader.searchState(), "idle");
        QVERIFY(reader.matches().isEmpty());
        openSearch();
        query("кот");
        QTRY_COMPARE_WITH_TIMEOUT(reader.searchState(), "noText", 15000);
        QVERIFY(reader.matches().isEmpty());
        click("showThumbnails");
        QTRY_VERIFY(item("thumbnail0") && item("thumbnail0")->isVisible());
    }
    void thumbnailRegression() {
        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto scans = QUrl::fromLocalFile(QFINDTESTDATA("scans.djvu"));
        const auto single = QUrl::fromLocalFile(QFINDTESTDATA("single.djvu"));
        // Recreate both the reader and the UI, keeping only the profile.
        for (int expected : {2, 3, 1}) {
            NavigationSession session(dir.path());
            auto &reader = session.reader;
            auto window = session.window;
            QVERIFY(window);
            QCOMPARE(reader.thumbnailColumns, expected);
            window->resize(960, 740);
            auto item = [window](const QString &name) { return visualChild(window->contentItem(), name); };
            auto click = [&](const QString &name) {
                QTRY_VERIFY2(item(name) && item(name)->isVisible(), qPrintable(name));
                auto target = item(name);
                QTest::mouseClick(window, Qt::LeftButton, {},
                                  target->mapToScene(target->boundingRect().center()).toPoint());
            };
            auto openPages = [&] {
                QTRY_VERIFY_WITH_TIMEOUT(
                    !reader.busy && item("viewer") && item("viewer")->property("ready").toBool(), 15000);
                click("contents");
                auto drawer = window->findChild<QObject *>("drawer");
                QTRY_VERIFY(drawer && drawer->property("opened").toBool());
                QCOMPARE(drawer->property("tab").toInt(), 1);
                QTRY_VERIFY(item("thumbnails") && item("thumbnails")->isVisible());
            };
            auto selected = [&](int columns) {
                auto button = item("choice" + QString::number(columns));
                return button && button->property("selected").toBool() &&
                       reader.thumbnailColumns == columns && item("thumbnails") &&
                       item("thumbnails")->property("columns").toInt() == columns;
            };
            auto choose = [&](int columns) {
                click("choice" + QString::number(columns));
                QTRY_VERIFY(selected(columns));
            };
            auto inView = [&](int index) {
                auto grid = item("thumbnails");
                auto tile = item("thumbnail" + QString::number(index));
                auto frame = item("thumbnailFrame" + QString::number(index));
                if (!grid || !tile || !tile->property("current").toBool() || !frame || !frame->isVisible())
                    return false;
                const auto bounds = frame->mapRectToItem(tile, frame->boundingRect());
                return grid->boundingRect().contains(frame->mapRectToItem(grid, frame->boundingRect())) &&
                       bounds.left() >= 4 && qAbs(bounds.center().x() - tile->width() / 2) <= 1 &&
                       bounds.bottom() <= tile->height() - 18;
            };
            reader.open(scans);
            openPages();
            QTRY_VERIFY(selected(expected));
            if (expected == 1)
                continue;
            auto viewer = item("viewer");
            auto grid = item("thumbnails");
            QVERIFY(viewer && grid);
            QTRY_COMPARE(grid->property("count").toInt(), 1000);
            QCOMPARE(viewer->property("chapterRemaining").toInt(), -1);
            auto jump = [&](int index) {
                QVERIFY(QMetaObject::invokeMethod(viewer, "jump", Q_ARG(QVariant, index), Q_ARG(QVariant, 0),
                                                  Q_ARG(QVariant, 0)));
                QTRY_VERIFY(inView(index));
            };
            if (expected == 2) {
                QVERIFY(!item("thumbnailSize") && !item("choice4"));
                auto selector = item("thumbnailColumns");
                QVERIFY(selector);
                auto caption = QAccessible::queryAccessibleInterface(selector);
                QVERIFY(caption);
                QCOMPARE(caption->text(QAccessible::Name), QStringLiteral("Страниц в ряду"));
                jump(0);
                for (int index : {0, 999}) {
                    jump(index);
                    for (int n : {1, 3, 2})
                        choose(n);
                    QTRY_VERIFY(inView(index));
                }
                jump(0);
                choose(3);
                QTRY_VERIFY(inView(0));
                auto endVisible = [&] {
                    auto frame = item("thumbnailFrame996");
                    return grid->property("atYEnd").toBool() && frame && frame->isVisible() &&
                           grid->boundingRect().contains(
                               frame->mapRectToItem(grid, frame->boundingRect()).center());
                };
                QTRY_VERIFY(QMetaObject::invokeMethod(grid, "positionViewAtEnd") && endVisible());
                click("thumbnail996");
                QTRY_VERIFY(inView(996));
                QVERIFY(QMetaObject::invokeMethod(viewer, "step", Q_ARG(QVariant, -1)));
                QTRY_VERIFY(inView(995));
                QVERIFY(QMetaObject::invokeMethod(viewer, "configure", Q_ARG(QVariant, 2), Q_ARG(QVariant, 0),
                                                  Q_ARG(QVariant, 1.25)));
                jump(41);
                for (int language : {1, 2}) {
                    reader.setLanguage(language);
                    QTRY_COMPARE(caption->text(QAccessible::Name), language == 1
                                                                       ? QStringLiteral("Страниц в ряду")
                                                                       : QStringLiteral("Pages per row"));
                    for (int theme : {0, 1}) {
                        reader.setTheme(theme);
                        window->resize(theme == 0 ? 960 : 480, theme == 0 ? 740 : 500);
                        QTRY_COMPARE(viewer->width(), double(window->width()));
                        for (int n : {2, 3, 1, 2}) {
                            choose(n);
                            QTRY_VERIFY(inView(41));
                            QCOMPARE(viewer->property("page").toInt(), 41);
                            QCOMPARE(viewer->property("effectiveZoom").toReal(), 1.25);
                            if (theme == 0 && n == 3)
                                QTRY_VERIFY(item("thumbnailFrame47") &&
                                            item("thumbnailFrame47")->isVisible());
                            if (qEnvironmentVariableIsSet("READER_SCREENSHOTS"))
                                QVERIFY(window->grabWindow().save(
                                    QString("thumbs-%1-%2-%3.png").arg(language).arg(theme).arg(n)));
                        }
                    }
                }
                reader.setLanguage(1);
            }
            const int saved = expected == 2 ? 3 : 1;
            choose(saved);
            click("choiceПоиск");
            QTRY_VERIFY(!grid->isVisible());
            click("choiceСтраницы");
            QTRY_VERIFY(grid->isVisible() && selected(saved));
            click("closeContents");
            QTRY_VERIFY(!window->findChild<QObject *>("drawer")->property("visible").toBool());
            openPages();
            QTRY_VERIFY(selected(saved));
            QVERIFY(QMetaObject::invokeMethod(window, "leave"));
            QTRY_VERIFY(!item("viewer"));
            reader.open(single);
            openPages();
            QTRY_VERIFY(selected(saved) && inView(0));
            for (int n : {1, 3, 2, saved})
                choose(n);
            QTRY_VERIFY(inView(0));
            click("thumbnail0");
            QCOMPARE(item("viewer")->property("page").toInt(), 0);
            QVERIFY(QMetaObject::invokeMethod(window, "leave"));
        }
    }
    void upgradedSpreadSearch() {
        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("normal.djvu");
        const auto privatePath = dir.filePath("private.djvu");
        QVERIFY(QFile::copy(QFINDTESTDATA("navigation.djvu"), path));
        QVERIFY(QFile::copy(path, privatePath));
        auto bytes = [](const QString &fileName) {
            QFile file(fileName);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        const auto original = bytes(path);
        QVERIFY(!original.isEmpty());

        // Recreate the 1.1.12 profile independently of the current writer.
        const auto connection = QUuid::createUuid().toString();
        {
            auto db = QSqlDatabase::addDatabase("QSQLITE", connection);
            db.setDatabaseName(dir.filePath("books.sqlite"));
            QVERIFY(db.open());
            QSqlQuery statement(db);
            QVERIFY(statement.exec("CREATE TABLE books (path TEXT PRIMARY KEY,title TEXT,total INTEGER,"
                                   "page INTEGER DEFAULT 0,fraction REAL DEFAULT 0,zoom REAL DEFAULT 1,"
                                   "horizontal REAL DEFAULT 0,stamp INTEGER,cover TEXT)"));
            QVERIFY(statement.exec("CREATE INDEX books_by_date ON books(stamp DESC)"));
            QVERIFY(statement.exec("PRAGMA user_version=1"));
            QVERIFY(
                statement.prepare("INSERT INTO books(path,title,total,page,fraction,zoom,horizontal,stamp)"
                                  " VALUES(?,'normal.djvu',201,51,0.5,1.75,0.25,1)"));
            statement.addBindValue(path);
            QVERIFY(statement.exec());
            QSettings prefs(dir.filePath("session.ini"), QSettings::IniFormat);
            prefs.setValue("last", path);
            const auto key =
                "display/" + QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256).toHex();
            prefs.setValue(QString::fromLatin1(key),
                           QVariantMap{{"mode", 2}, {"separateCover", true}, {"pageTheme", 2}});
            prefs.sync();
            QCOMPARE(prefs.status(), QSettings::NoError);
        }
        QSqlDatabase::removeDatabase(connection);
        NavigationSession session(dir.path());
        auto &reader = session.reader;
        auto window = session.window;
        QVERIFY(window);
        window->resize(1024, 740);
        auto item = [window](const QString &name) { return visualChild(window->contentItem(), name); };
        reader.resume();
        QTRY_VERIFY(!reader.busy && item("viewer") && item("viewer")->property("ready").toBool());
        auto viewer = item("viewer");
        QCOMPARE(viewer->property("page").toInt(), 51);
        QCOMPARE(viewer->property("mode").toInt(), 2);
        QCOMPARE(viewer->property("pageTheme").toInt(), 2);
        QVERIFY(viewer->property("separateCover").toBool());
        QCOMPARE(viewer->property("effectiveZoom").toReal(), 1.75);
        auto scroll = item("scroll");
        QVERIFY(scroll);
        const auto rangeX = scroll->property("contentWidth").toReal() - scroll->width();
        const auto rangeY = scroll->property("contentHeight").toReal() - scroll->height();
        QVERIFY(rangeX > 0 && rangeY > 0);
        QVERIFY(qAbs(scroll->property("contentX").toReal() - rangeX / 4) < 1);
        QVERIFY(qAbs(scroll->property("contentY").toReal() - rangeY / 2) < 1);

        // A separate cover puts page 54 on the left. Pairing from the cover puts it on the right.
        auto searchSpread = [&](QQuickItem *view, int first) {
            QVERIFY(QMetaObject::invokeMethod(view, "openSearch"));
            auto panel = window->findChild<QObject *>("drawer");
            QTRY_VERIFY(panel && panel->property("opened").toBool());
            auto field = item("searchField");
            QVERIFY(field);
            field->setProperty("text", "Белый кот");
            QVERIFY(QMetaObject::invokeMethod(field, "textEdited"));
            QTRY_COMPARE_WITH_TIMEOUT(reader.searchState(), "ready", 15000);
            QCOMPARE(reader.matches().size(), 2);
            QVERIFY(QMetaObject::invokeMethod(view, "visitMatch", Q_ARG(QVariant, 0)));
            QTRY_COMPARE(view->property("page").toInt(), 53);
            QCOMPARE(view->property("first").toInt(), first);
            QCOMPARE(view->property("columns").toInt(), 2);
            QCOMPARE(view->property("activeHit").toInt(), 0);
            QVERIFY(panel->property("opened").toBool());
            QVERIFY(field->hasActiveFocus());
            QTest::keyClick(window, Qt::Key_Return);
            QTRY_COMPARE(view->property("page").toInt(), 169);
            QCOMPARE(view->property("first").toInt(), first + 116);
            QCOMPARE(view->property("activeHit").toInt(), 1);
            auto viewport = item("scroll");
            QVERIFY(viewport);
            QVERIFY(panel->property("opened").toBool());
            const auto zoom = first == 53 ? 1.75 : 1.0;
            QCOMPARE(view->property("effectiveZoom").toReal(), zoom);
            const auto boxes = reader.matches().at(1).toMap().value("rects").toList();
            QVERIFY(!boxes.isEmpty());
            auto correctHighlight = [&] {
                auto visible = viewport->boundingRect();
                if (panel->property("visible").toBool())
                    visible.setLeft(panel->property("width").toReal());
                QList<QQuickItem *> pending{viewport};
                int found = 0;
                while (!pending.isEmpty()) {
                    auto child = pending.takeLast();
                    if (child->isVisible() && child->property("box").isValid() &&
                        child->parentItem()->property("pageIndex").toInt() == 169) {
                        const auto hit = child->mapRectToItem(viewport, child->boundingRect());
                        if (hit.isEmpty() || !visible.contains(hit))
                            return false;
                        ++found;
                    }
                    pending.append(child->childItems());
                }
                return found == boxes.size();
            };
            QTRY_VERIFY(correctHighlight());
            QVERIFY(QMetaObject::invokeMethod(view, "travel", Q_ARG(QVariant, false)));
            QCOMPARE(view->property("page").toInt(), 53);
            QCOMPARE(view->property("activeHit").toInt(), 0);
            QVERIFY(QMetaObject::invokeMethod(view, "travel", Q_ARG(QVariant, true)));
            QCOMPARE(view->property("page").toInt(), 169);
            QCOMPARE(view->property("activeHit").toInt(), 1);
            QTRY_VERIFY(correctHighlight());
            if (first == 53)
                QVERIFY(view->property("searchOffset").toReal() > 0);
            else
                QCOMPARE(view->property("searchOffset").toReal(), 0.);
            const auto width = view->property("sheetWidth").toReal();
            const auto x = viewport->property("contentX").toReal();
            QVERIFY(QMetaObject::invokeMethod(panel, "close"));
            QTRY_VERIFY(!panel->property("visible").toBool());
            QTRY_VERIFY(correctHighlight());
            QCOMPARE(view->property("searchOffset").toReal(), 0.);
            QCOMPARE(view->property("sheetWidth").toReal(), width);
            QCOMPARE(viewport->property("contentX").toReal(), x);
            QCOMPARE(view->property("activeHit").toInt(), 1);
            QVERIFY(QMetaObject::invokeMethod(view, "openSearch"));
            QTRY_VERIFY(panel->property("opened").toBool());
            QCOMPARE(field->property("text").toString(), QStringLiteral("Белый кот"));
            QTRY_VERIFY(correctHighlight());
            window->resize(850, 740);
            QTRY_COMPARE(viewport->width(), 850.);
            QTest::keyClick(window, Qt::Key_Return);
            QTRY_COMPARE(view->property("activeHit").toInt(), 0);
            QTRY_VERIFY(!panel->property("visible").toBool());
            QCOMPARE(view->property("effectiveZoom").toReal(), zoom);
            window->resize(1024, 740);
            QTRY_COMPARE(viewport->width(), 1024.);
        };
        searchSpread(viewer, 53);
        QVERIFY(QMetaObject::invokeMethod(window, "leave"));
        const auto history = reader.recent();
        QCOMPARE(history.size(), 1);
        reader.openPrivate(QUrl::fromLocalFile(privatePath));
        QTRY_VERIFY(!reader.busy && item("viewer") && item("viewer")->property("ready").toBool());
        QVERIFY(reader.isPrivate());
        auto privateView = item("viewer");
        QVERIFY(QMetaObject::invokeMethod(privateView, "configure", Q_ARG(QVariant, 2), Q_ARG(QVariant, 0),
                                          Q_ARG(QVariant, 1.0)));
        QVERIFY(QMetaObject::invokeMethod(privateView, "changeCover", Q_ARG(QVariant, false)));
        searchSpread(privateView, 52);
        QVERIFY(QMetaObject::invokeMethod(window, "leave"));
        QCOMPARE(reader.recent(), history);
        QCOMPARE(reader.searchState(), "idle");
        QVERIFY(reader.matches().isEmpty());
        QCOMPARE(bytes(path), original);
        QCOMPARE(bytes(privatePath), original);
    }
    void navigationScreenshot() {
        if (!qEnvironmentVariableIsSet("READER_NAV_SAMPLE"))
            return;

        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        ReleaseNetwork network;
        network.body = R"({"draft":false,"prerelease":false,"tag_name":"v1.0.0"})";
        Updates updates(dir.path(), &network);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        reader.setTheme(0);
        window->resize(1680, 920);
        reader.openPrivate(QUrl::fromLocalFile(qEnvironmentVariable("READER_NAV_SAMPLE")));
        auto item = [window](const QString &name) { return visualChild(window->contentItem(), name); };
        QTRY_VERIFY_WITH_TIMEOUT(!reader.busy && item("viewer") && item("viewer")->property("ready").toBool(),
                                 15000);
        auto v = item("viewer");
        QVERIFY(QMetaObject::invokeMethod(v, "navigate"));
        auto drawer = window->findChild<QObject *>("drawer");
        QTRY_VERIFY(drawer && drawer->property("opened").toBool());
        drawer->setProperty("tab", 1);
        QTest::qWait(1500);
        window->grabWindow().save("navigation.png");
        QVERIFY(QMetaObject::invokeMethod(v, "openSearch"));
        auto field = item("searchField");
        field->setProperty("text", qEnvironmentVariable("READER_QUERY", "море"));
        QVERIFY(QMetaObject::invokeMethod(field, "textEdited"));
        QTRY_VERIFY_WITH_TIMEOUT(reader.searchState() != "searching", 30000);
        qInfo() << reader.searchState() << reader.matches().size();
        if (!reader.matches().isEmpty())
            QVERIFY(QMetaObject::invokeMethod(v, "visitMatch", Q_ARG(QVariant, 0)));
        QTest::qWait(600);
        window->grabWindow().save("results.png");
    }
    void flow() {
        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        ReleaseNetwork network;
        network.body =
            R"({"draft":false,"prerelease":false,"tag_name":"v9.0.0","body":"- В библиотеке можно искать книги по названию и открывать их с сохранённой страницы.\n- В настройках чтения можно выбрать светлую, тёмную или системную тему.\n- Откройте свойства документа, чтобы узнать разрешение скана и проверить наличие текстового слоя.\n- Навигация теперь находится у шкалы прогресса. В книге без оглавления она открывает миниатюры.\n- Лупа и автопрокрутка доступны на верхней панели."})";
        Updates updates(dir.path(), &network);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        auto capture = [&](const QString &name) {
            QTest::qWait(350);
            if (qEnvironmentVariableIsSet("READER_SCREENSHOTS"))
                window->grabWindow().save(name + ".png");
        };
        QCOMPARE(reader.theme, 2);
        QCOMPARE(window->property("night").toBool(), reader.systemDark());
        reader.setTheme(0);
        capture("home");
        auto kit = window->property("kit").value<QObject *>();
        auto openButton = visualChild(window->contentItem(), "openFileButton");
        auto homeTheme = visualChild(window->contentItem(), "themeButton");
        QVERIFY(kit && openButton && homeTheme);
        QCOMPARE(openButton->height(), kit->property("buttonHeight").toReal());
        QCOMPARE(homeTheme->height(), kit->property("compactHeight").toReal());
        auto pattern = visualChild(window->contentItem(), "libraryPattern");
        QVERIFY(pattern);
        QTRY_VERIFY(pattern->property("loaded").toBool());
        auto updateButton = visualChild(window->contentItem(), "updatesButton");
        QVERIFY(updateButton && !updateButton->isVisible());
        auto check = window->findChild<QObject *>("checkUpdatesAction");
        QVERIFY(check);
        reader.busy = true;
        emit reader.changed();
        QVERIFY(!check->property("enabled").toBool());
        reader.busy = false;
        emit reader.changed();
        QVERIFY(check->property("enabled").toBool());
        QVERIFY(QMetaObject::invokeMethod(check, "trigger"));
        QTRY_COMPARE(updates.version(), "9.0.0");
        QTRY_VERIFY(updateButton->isVisible());
        QCOMPARE(network.requests, 1);
        auto panel = window->findChild<QObject *>("updatePanel");
        QVERIFY(panel && panel->property("visible").toBool());
        QVERIFY(!visualChild(window->contentItem(), "autoUpdates"));
        auto dismiss = visualChild(window->contentItem(), "updateDismiss");
        auto action = visualChild(window->contentItem(), "updateAction");
        QVERIFY(dismiss && action);
        QTRY_COMPARE(dismiss->height(), action->height());
        QCOMPARE(dismiss->height(), 40);
        QVERIFY(action->x() - dismiss->x() - dismiss->width() >= 9);
        auto closeButton = visualChild(window->contentItem(), "closeUpdates");
        QVERIFY(closeButton);
        auto notes = visualChild(window->contentItem(), "releaseNotes");
        auto bar = visualChild(window->contentItem(), "notesScrollBar");
        auto entry = visualChild(window->contentItem(), "noteEntry");
        QVERIFY(notes && bar && entry && entry->property("bullet").toBool());
        const auto size = window->size();
        for (const auto &target : {size, QSize(480, 500)}) {
            window->resize(target);
            QTRY_COMPARE(window->size(), target);
            // The close button must stay flush with the right edge of the padded content.
            const auto right = [&] {
                return (window->width() + panel->property("width").toReal()) / 2 -
                       panel->property("rightPadding").toReal();
            };
            QTRY_VERIFY(qAbs(closeButton->mapToScene({closeButton->width(), 0}).x() - right()) <= 1);
            QTRY_VERIFY(notes->property("contentHeight").toReal() > notes->height());
            QTRY_VERIFY(bar->isVisible() && bar->opacity() > 0);
            QVERIFY(panel->property("height").toReal() <= window->height());
            capture(target == size ? "updates" : "updates-small");
            notes->setProperty("contentY", notes->property("contentHeight").toReal() - notes->height());
            QTRY_VERIFY(notes->property("atYEnd").toBool());
            notes->setProperty("contentY", 0);
        }
        QTest::mouseClick(window, Qt::LeftButton, {}, closeButton->mapToScene({15, 15}).toPoint());
        window->resize(size);
        QTRY_COMPARE(window->size(), size);
        QTRY_VERIFY(!panel->property("visible").toBool());
        network.body = R"({"draft":false,"prerelease":false,"tag_name":"v0.0.1"})";
        QTest::mouseClick(window, Qt::LeftButton, {}, updateButton->mapToScene({15, 15}).toPoint());
        QCOMPARE(network.requests, 1);
        auto refresh = visualChild(window->contentItem(), "refreshUpdates");
        QVERIFY(refresh && refresh->isVisible());
        network.status = 429;
        QTest::mouseClick(window, Qt::LeftButton, {}, refresh->mapToScene({15, 15}).toPoint());
        QTRY_VERIFY(!updates.busy() && !updates.error().isEmpty());
        QCOMPARE(updates.version(), "9.0.0");
        QVERIFY(updateButton->isVisible());
        network.status = 200;
        QTest::mouseClick(window, Qt::LeftButton, {}, refresh->mapToScene({15, 15}).toPoint());
        QTRY_VERIFY(!updates.busy() && updates.version().isEmpty());
        QTRY_VERIFY(panel->property("visible").toBool() && !updates.busy());
        QCOMPARE(network.requests, 3);
        QVERIFY(!updateButton->isVisible());
        capture("current");
        if (qEnvironmentVariableIsSet("READER_SCREENSHOTS")) {
            reader.setTheme(1);
            capture("updates-night");
            reader.setTheme(2);
            capture("updates-system");
            reader.setTheme(0);
        }
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!panel->property("visible").toBool());
        auto path = qEnvironmentVariable("READER_SAMPLE", QFINDTESTDATA("book.djvu"));
        QMimeData mime;
        mime.setUrls({QUrl::fromLocalFile(path)});
#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
        QPointF point(window->width() / 2.0, 140);
#else
        QPoint point(window->width() / 2, 140);
#endif
        QDragEnterEvent enter(point, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(window, &enter);
        QVERIFY(enter.isAccepted());
        QTRY_VERIFY(pattern->property("dragging").toBool());
        if (qEnvironmentVariableIsSet("READER_SCREENSHOTS"))
            capture("drag");
        QDropEvent drop(point, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(window, &drop);
        QVERIFY(drop.isAccepted());
        QTRY_VERIFY_WITH_TIMEOUT(!reader.busy, 15000);
        QVERIFY2(!reader.book.isEmpty(), qPrintable(reader.error));
        auto viewer = [&] { return window->findChild<QQuickItem *>("viewer"); };
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        auto contents = window->findChild<QQuickItem *>("contents");
        QVERIFY(contents && contents->isVisible());
        capture("reader");
        auto settings = window->findChild<QQuickItem *>("display");
        QVERIFY(settings);
        QTest::mouseClick(window, Qt::LeftButton, {}, settings->mapToScene({15, 15}).toPoint());
        capture("settings");
        if (qEnvironmentVariableIsSet("READER_SCREENSHOTS") && qEnvironmentVariableIsSet("READER_SAMPLE")) {
            reader.setTheme(1);
            QVERIFY(QMetaObject::invokeMethod(viewer(), "configure", Q_ARG(QVariant, 2), Q_ARG(QVariant, 0),
                                              Q_ARG(QVariant, 1)));
            QVERIFY(QMetaObject::invokeMethod(viewer(), "step", Q_ARG(QVariant, 1)));
            capture("night-spread");
            QVERIFY(QMetaObject::invokeMethod(viewer(), "step", Q_ARG(QVariant, -1)));
            QVERIFY(QMetaObject::invokeMethod(viewer(), "configure", Q_ARG(QVariant, 0), Q_ARG(QVariant, 0),
                                              Q_ARG(QVariant, 1)));
            reader.setTheme(0);
        }
        QMetaObject::invokeMethod(window->findChild<QObject *>("readingPanel"), "close");
        QTest::qWait(350);
        QTest::mouseClick(window, Qt::LeftButton, {}, contents->mapToScene({15, 15}).toPoint());
        capture("toc");
        auto drawer = window->findChild<QObject *>("drawer");
        QVERIFY(drawer && drawer->property("opened").toBool());
        const auto outline = reader.book.value("outline").toList();
        QVERIFY(outline.size() >= 2);
        const int destination = outline.at(1).toMap().value("page").toInt();
        if (!qEnvironmentVariableIsSet("READER_SAMPLE"))
            QCOMPARE(destination, 1);
        auto chapter = visualChild(window->contentItem(), "chapter1");
        QVERIFY(chapter);
        QTest::mouseClick(window, Qt::LeftButton, {}, chapter->mapToScene({100, 15}).toPoint());
        QTRY_COMPARE(viewer()->property("page").toInt(), destination);
        auto returnButton = visualChild(window->contentItem(), "returnPage");
        QVERIFY(returnButton);
        if (window->width() > 850) {
            QVERIFY(!returnButton->isVisible());
            QVERIFY(drawer->property("opened").toBool());
            QVERIFY(QMetaObject::invokeMethod(drawer, "close"));
        }
        QTRY_VERIFY(!drawer->property("visible").toBool());
        if (!qEnvironmentVariableIsSet("READER_SAMPLE")) {
            QTRY_VERIFY(returnButton->isVisible());
            QTest::mouseClick(window, Qt::LeftButton, {}, returnButton->mapToScene({20, 15}).toPoint());
            QTRY_COMPARE(viewer()->property("page").toInt(), 0);
        }
        QTest::qWait(400);
        QVERIFY(viewer());
        QVERIFY(QMetaObject::invokeMethod(viewer(), "jump", Q_ARG(QVariant, 1), Q_ARG(QVariant, .2),
                                          Q_ARG(QVariant, 0)));
        QCOMPARE(viewer()->property("page").toInt(), 1);
        QMetaObject::invokeMethod(window, "leave");
        QVERIFY(reader.book.isEmpty());
        capture("history");
        auto first = visualChild(window->contentItem(), "recent0");
        QVERIFY(first);
        auto search = visualChild(window->contentItem(), "search");
        QVERIFY(search);
        search->setProperty("text", "no-match-000000");
        QTRY_VERIFY(!visualChild(window->contentItem(), "recent0"));
        search->setProperty("text", "");
        QTRY_VERIFY(visualChild(window->contentItem(), "recent0"));
        first = visualChild(window->contentItem(), "recent0");
        reader.setTheme(1);
        capture("dark");
        reader.setTheme(2);
        capture("system");
        reader.setTheme(0);
        QTest::mouseClick(window, Qt::LeftButton, {}, first->mapToScene({80, 30}).toPoint());
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        QCOMPARE(viewer()->property("page").toInt(), 1);
        capture("resumed");
        QVERIFY(qAbs(reader.book["fraction"].toDouble() - .2) < .002);
        QMetaObject::invokeMethod(window, "leave");
        window->resize(480, 500);
        reader.open(QUrl::fromLocalFile(QFINDTESTDATA("single.djvu")));
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        auto nav = window->findChild<QQuickItem *>("contents");
        QVERIFY(nav && nav->isVisible());
        QTest::mouseClick(window, Qt::LeftButton, {}, nav->mapToScene({15, 15}).toPoint());
        QTRY_VERIFY(visualChild(window->contentItem(), "thumbnail0"));
        auto thumb = visualChild(window->contentItem(), "thumbnail0");
        QTRY_VERIFY(window->findChild<QObject *>("drawer")->property("opened").toBool());
        QTest::mouseClick(window, Qt::LeftButton, {}, thumb->mapToScene({25, 25}).toPoint());
        QTRY_VERIFY(!window->findChild<QObject *>("drawer")->property("visible").toBool());
        auto fileName = viewer()->findChild<QQuickItem *>("fileName");
        auto infoButton = viewer()->findChild<QQuickItem *>("infoButton");
        QVERIFY(fileName && infoButton);
        fileName->setProperty("text", QString(200, 'A') + ".djvu");
        QTRY_VERIFY(fileName->property("truncated").toBool());
        QVERIFY(infoButton->isVisible());
        QVERIFY(infoButton->x() + infoButton->width() <= infoButton->parentItem()->width());
        capture("compact");
        QTest::keyClick(window, Qt::Key_F8);
        QTest::mouseMove(window, {250, window->height() - 4});
        QTRY_VERIFY(nav->isVisible());
        QTest::mouseClick(window, Qt::LeftButton, {}, nav->mapToScene({15, 15}).toPoint());
        QTRY_VERIFY(window->findChild<QObject *>("drawer")->property("opened").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!window->findChild<QObject *>("drawer")->property("visible").toBool());
        QTest::mouseMove(window, {250, 300});
        QTRY_VERIFY(!nav->isVisible());
        QVERIFY(viewer()->property("panelsHidden").toBool());
        auto singleProgress = viewer()->findChild<QQuickItem *>("readingProgress");
        QVERIFY(singleProgress && !singleProgress->isVisible());
        QTest::keyClick(window, Qt::Key_Escape);
        auto display = window->findChild<QQuickItem *>("display");
        QVERIFY(display);
        auto themeButton = viewer()->findChild<QQuickItem *>("themeButton");
        QVERIFY(themeButton && themeButton->isVisible());
        QVERIFY(themeButton->mapToScene({themeButton->width(), 0}).x() <= display->mapToScene({0, 0}).x());
        QVERIFY(display->mapToScene({display->width(), 0}).x() <= window->width());
        QTest::mouseClick(window, Qt::LeftButton, {}, themeButton->mapToScene({15, 15}).toPoint());
        capture("reader-theme");
        QTRY_VERIFY(viewer()->property("popupOpen").toBool());
        auto night = visualChild(window->contentItem(), "theme1");
        QVERIFY(night && night->isVisible());
        QTest::mouseClick(window, Qt::LeftButton, {}, night->mapToScene({15, 15}).toPoint());
        QTRY_VERIFY(!viewer()->property("popupOpen").toBool());
        QCOMPARE(viewer()->property("tone").toInt(), 1);
        QTest::mouseClick(window, Qt::LeftButton, {}, display->mapToScene({15, 15}).toPoint());
        capture("compact-panel");
        QVERIFY(window->findChild<QObject *>("readingPanel")->property("opened").toBool());
        auto trimToggle = visualChild(window->contentItem(), "trimToggle");
        QVERIFY(trimToggle && trimToggle->isVisible());
        const auto clickControl = [window](QQuickItem *control) {
            QTest::mouseClick(window, Qt::LeftButton, {},
                              control->mapToScene(control->boundingRect().center()).toPoint());
        };
        const bool trimmed = viewer()->property("trim").toBool();
        clickControl(trimToggle);
        QTRY_COMPARE(viewer()->property("trim").toBool(), !trimmed);
        clickControl(trimToggle);
        QTRY_COMPARE(viewer()->property("trim").toBool(), trimmed);
        auto single = visualChild(window->contentItem(), "choiceСтраница");
        auto continuous = visualChild(window->contentItem(), "choiceЛента");
        QVERIFY(single && continuous);
        clickControl(single);
        QTRY_COMPARE(viewer()->property("mode").toInt(), 1);
        auto option = QAccessible::queryAccessibleInterface(single);
        QVERIFY(option);
        QCOMPARE(option->role(), QAccessible::RadioButton);
        QVERIFY(option->state().checked);
        clickControl(continuous);
        QTRY_COMPARE(viewer()->property("mode").toInt(), 0);
        QVERIFY(!option->state().checked);
        QVERIFY(!visualChild(window->contentItem(), "progressToggle"));
        auto pageTheme = visualChild(window->contentItem(), "pageTheme");
        QVERIFY(pageTheme);
        auto pageLabel = pageTheme->property("contentItem").value<QQuickItem *>();
        QVERIFY(pageLabel);
        QTRY_VERIFY(!pageLabel->property("truncated").toBool());
        pageTheme->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Down);
        QTRY_COMPARE(viewer()->property("tone").toInt(), 0);
        QVERIFY(window->property("night").toBool());
        QTest::keyClick(window, Qt::Key_Up);
        QTRY_COMPARE(viewer()->property("tone").toInt(), 1);
        auto spread = visualChild(window->contentItem(), "choiceРазворот");
        QVERIFY(spread);
        clickControl(spread);
        auto separate = visualChild(window->contentItem(), "coverToggle");
        QVERIFY(separate);
        QTRY_VERIFY(separate->isVisible());
        auto indicatorX = [](QQuickItem *toggle) {
            auto indicator = toggle->property("indicator").value<QQuickItem *>();
            return indicator ? indicator->mapToScene({0, 0}).x() : -1.;
        };
        QTRY_VERIFY(indicatorX(separate) > separate->mapToScene({separate->width() / 2, 0}).x());
        QTRY_COMPARE(indicatorX(trimToggle), indicatorX(separate));
        auto rotation = visualChild(window->contentItem(), "rotationLabel");
        QVERIFY(rotation);
        QTRY_VERIFY(rotation->mapToScene({0, 0}).y() >=
                    trimToggle->mapToScene({0, trimToggle->height()}).y());
        capture("separate-cover");
        clickControl(separate);
        QTRY_VERIFY(!viewer()->property("separateCover").toBool());
        clickControl(continuous);
        QTRY_VERIFY(!separate->isVisible());
        QCOMPARE(window->findChild<QObject *>("readingPanel")->property("height").toReal(),
                 viewer()->height());
        auto slider = visualChild(window->contentItem(), "sliderЯркость");
        QVERIFY(slider);
        QTest::mouseClick(window, Qt::LeftButton, {},
                          slider->mapToScene({slider->width() * .8, slider->height() / 2}).toPoint());
        QVERIFY(viewer()->property("brightness").toInt() > 0);
        auto readingTitle = visualChild(window->contentItem(), "readingTitle");
        auto closeReading = visualChild(window->contentItem(), "closeReading");
        auto options = visualChild(window->contentItem(), "readingOptions");
        auto resetBook = visualChild(window->contentItem(), "resetBook");
        QVERIFY(readingTitle && closeReading && options && resetBook);
        auto flick = options->property("contentItem").value<QQuickItem *>();
        QVERIFY(flick);
        const auto titleAt = readingTitle->mapToScene({0, 0});
        const auto closeAt = closeReading->mapToScene({15, 15});
        const auto end = flick->property("contentHeight").toReal() - flick->height();
        QVERIFY(end > 0);
        flick->setProperty("contentY", end);
        capture("compact-scrolled");
        QVERIFY(flick->property("contentY").toReal() > 0);
        QVERIFY(resetBook->mapToScene({0, resetBook->height()}).y() <= window->height() + 1);
        QCOMPARE(readingTitle->mapToScene({0, 0}), titleAt);
        QCOMPARE(closeReading->mapToScene({15, 15}), closeAt);
        QTest::mouseClick(window, Qt::LeftButton, {}, closeAt.toPoint());
        QTRY_VERIFY(!window->findChild<QObject *>("readingPanel")->property("visible").toBool());
        QMetaObject::invokeMethod(window, "leave");
        QTest::qWait(150);
        QTRY_VERIFY(window->property("night").toBool());
        QCOMPARE(reader.theme, 1);
        auto button = visualChild(window->contentItem(), "themeButton");
        QVERIFY(button);
        QTest::mouseClick(window, Qt::LeftButton, {}, button->mapToScene({15, 15}).toPoint());
        capture("theme-menu");
        QTRY_VERIFY(visualChild(window->contentItem(), "theme2"));
        auto systemChoice = visualChild(window->contentItem(), "theme2");
        QTest::mouseClick(window, Qt::LeftButton, {}, systemChoice->mapToScene({15, 15}).toPoint());
        QTRY_COMPARE(reader.theme, 2);
        reader.open(QUrl::fromLocalFile(path));
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        QCOMPARE(viewer()->property("tone").toInt(), int(reader.systemDark()));
        window->resize(960, 740);
        QTest::qWait(100);
        QTest::keyClick(window, Qt::Key_I, Qt::ControlModifier);
        auto info = window->findChild<QObject *>("bookInfo");
        QVERIFY(info);
        QTRY_VERIFY(info->property("visible").toBool());
        QTRY_VERIFY(info->property("details").toMap().contains("width"));
        capture("properties");
    }
    void libraryFiles() {
        if (QGuiApplication::platformName() != "offscreen")
            QSKIP("Use the isolated offscreen clipboard");
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        ReleaseNetwork network;
        Updates updates(dir.path(), &network);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        window->resize(480, 500);
        QTRY_VERIFY(window->isActive());
        auto child = [&](const QString &name) { return visualChild(window->contentItem(), name); };
        auto click = [&](const QString &name) {
            // The notification column is positioned during the next Qt Quick polish pass.
            QTRY_VERIFY(child(name) && child(name)->isVisible() && child(name)->width() > 12 &&
                        child(name)->height() > 12 &&
                        window->contentItem()->contains(child(name)->mapToScene({12, 12})));
            QTest::mouseClick(window, Qt::LeftButton, {}, child(name)->mapToScene({12, 12}).toPoint());
        };
        auto clipboard = QGuiApplication::clipboard();
        auto absent = new QMimeData;
        absent->setUrls({QUrl::fromLocalFile(dir.filePath("Три мушкетёра.djvu"))});
        clipboard->setMimeData(absent);
        reader.pasteFile();
        QTRY_VERIFY(!reader.busy);
        QVERIFY(reader.recent().isEmpty());
        QVERIFY(reader.error.contains("Три мушкетёра.djvu"));
        QTRY_VERIFY(child("dismissFailure") && child("dismissFailure")->isVisible());
        QTest::qWait(100);
        if (qEnvironmentVariableIsSet("READER_SCREENSHOTS"))
            window->grabWindow().save("unavailable.png");
        QTRY_VERIFY_WITH_TIMEOUT(reader.error.isEmpty(), 7500);
        reader.open(QUrl::fromLocalFile(dir.filePath("Вторая книга.djvu")));
        QTRY_VERIFY(!reader.busy);
        QTest::qWait(100);
        click("dismissFailure");
        QTRY_VERIFY(reader.error.isEmpty());
        clipboard->setText("no file");
        reader.pasteFile();
        QVERIFY(!reader.busy);
        for (const auto &ext : {".djv", ".DJVU"}) {
            const auto path = dir.filePath(
                QString("Книга с пробелами и очень длинным именем для проверки переноса строки") + ext);
            // Exercise the real metadata path instead of assigning a map to a QML var.
            QFile source(QFINDTESTDATA("single.djvu"));
            QVERIFY(source.open(QIODevice::ReadOnly));
            auto data = source.readAll();
            const auto title = QByteArray(450, 'x');
            const auto annotation = QByteArray("(metadata (Title \"") + title +
                                    "\") (Author \"Example\") (Year \"2026\") (Subject \"Test\"))";
            QDataStream out(&data, QIODevice::ReadWrite);
            QVERIFY(out.device()->seek(data.size()));
            out.writeRawData("ANTa", 4);
            out << quint32(annotation.size());
            out.writeRawData(annotation.constData(), annotation.size());
            if (annotation.size() % 2)
                out << quint8(0);
            QVERIFY(out.device()->seek(8));
            out << quint32(data.size() - 12);
            QFile target(path);
            QVERIFY(target.open(QIODevice::WriteOnly));
            QCOMPARE(target.write(data), data.size());
            target.close();
            auto mime = new QMimeData;
            mime->setUrls({QUrl::fromLocalFile(path)});
            clipboard->setMimeData(mime);
            QTest::keyClick(window, Qt::Key_V, Qt::ControlModifier);
            QTRY_COMPARE(reader.book.value("path").toString(), path);
            QTRY_VERIFY(child("viewer") && child("viewer")->property("ready").toBool());
            QTest::keyClick(window, Qt::Key_I, Qt::ControlModifier);
            QTRY_VERIFY(child("copyPath"));
            QPointer<QObject> panel = child("viewer")->findChild<QObject *>("bookInfo");
            QVERIFY(panel);
            QTRY_VERIFY(panel->property("details").toMap().contains("width"));
            const auto fields = panel->property("details").toMap().value("fields").toMap();
            QCOMPARE(fields.value("Title").toString(), QString::fromLatin1(title));
            QTRY_VERIFY(child("propertyValue_Название"));
            QTRY_VERIFY(child("propertyValue_Название")->property("lineCount").toInt() > 1);
            auto scroll = child("propertyScroll");
            QVERIFY(scroll);
            QTRY_VERIFY(scroll->property("contentHeight").toReal() > scroll->height());
            // Wait for the popup to finish resizing before using its keyboard and footer controls.
            QTRY_VERIFY(panel && panel->property("opened").toBool());
            QTRY_VERIFY(scroll->height() > 0);
            scroll->forceActiveFocus();
            QTRY_VERIFY(scroll->hasActiveFocus());
            QTest::keyClick(window, Qt::Key_End);
            QTRY_VERIFY(scroll->property("contentY").toReal() > 0);
            QTest::keyClick(window, Qt::Key_Home);
            QTRY_COMPARE(scroll->property("contentY").toReal(), 0.);
            click("copyPath");
            QCOMPARE(clipboard->text(), QDir::toNativeSeparators(path));
            QTest::keyClick(window, Qt::Key_Escape);
            QTRY_VERIFY(panel && !panel->property("visible").toBool());
            QMetaObject::invokeMethod(window, "leave");
            QTRY_VERIFY(panel.isNull());
            QTRY_VERIFY(child("forget0"));
            click("forget0");
            QTRY_COMPARE(reader.pendingCount(), 1);
            click("undoForget");
            QCOMPARE(reader.pendingCount(), 0);
            QCOMPARE(reader.recent().value(0).toMap().value("path").toString(), path);
            QTRY_VERIFY(child("search"));
            child("search")->forceActiveFocus();
            clipboard->setText("Книга");
            QTest::keyClick(window, Qt::Key_V, Qt::ControlModifier);
            QCOMPARE(child("search")->property("text").toString(), QString("Книга"));
            child("search")->setProperty("text", "");
            QTest::keyClick(window, Qt::Key_Escape);
            QTRY_VERIFY(!child("search")->hasActiveFocus());
        }
        QCOMPARE(reader.recent().size(), 2);
        const auto removed = reader.recent().first().toMap().value("path").toString();
        QVERIFY(QFile::remove(removed));
        click("recent0");
        QTRY_VERIFY(!reader.busy);
        QVERIFY(reader.error.isEmpty());
        QTRY_VERIFY(child("recentStatus0"));
        QCOMPARE(child("recentStatus0")->property("text").toString(),
                 QString("Файл недоступен. Выберите его заново."));
        QCOMPARE(reader.recent().size(), 2);
        click("forget1");
        reader.open(QUrl::fromLocalFile(dir.filePath("Нет файла.djvu")));
        QTRY_VERIFY(!reader.busy);
        QVERIFY(!reader.error.isEmpty());
        QTRY_VERIFY(child("undoForget")->isVisible());
        QTRY_VERIFY(child("dismissFailure")->isVisible());
        QTest::qWait(100);
        QVERIFY(child("dismissFailure")->mapToScene({0, 34}).y() <
                child("undoForget")->mapToScene({0, 0}).y());
        click("openFailure");
        QVERIFY(!reader.busy);
        QVERIFY(!window->findChild<QObject *>("filePicker")->property("visible").toBool());
        click("undoForget");
        QCOMPARE(reader.recent().size(), 2);
        QVERIFY(!reader.error.isEmpty());
        reader.open(QUrl::fromLocalFile(removed));
        QVERIFY(reader.error.isEmpty());
        QTRY_VERIFY(!reader.busy);
    }
    void menusAndSwitching() {
        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        ReleaseNetwork network;
        network.body = R"({"draft":false,"prerelease":false,"tag_name":"v9.0.0"})";
        Updates updates(dir.path(), &network);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QTRY_VERIFY(window->isActive());
        auto bar = window->findChild<QQuickItem *>("appMenus");
        auto file = window->findChild<QObject *>("fileMenu");
        auto viewer = [&] { return window->findChild<QQuickItem *>("viewer"); };
        QVERIFY(bar && file);
        QVERIFY(!bar->isVisible());
        QTest::keyClick(window, Qt::Key_Alt);
        QTRY_VERIFY(bar->isVisible() && file->property("visible").toBool());
        QTest::qWait(100);
        if (qEnvironmentVariableIsSet("READER_SCREENSHOTS"))
            window->grabWindow().save("file-menu.png");
        QVERIFY(!window->findChild<QObject *>("editMenu"));
        QTest::keyClick(window, Qt::Key_Right);
        auto viewMenu = window->findChild<QObject *>("viewMenu");
        QVERIFY(viewMenu);
        QTRY_VERIFY_WITH_TIMEOUT(viewMenu->property("visible").toBool(), 1000);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY_WITH_TIMEOUT(!bar->isVisible(), 1000);
        auto book = QUrl::fromLocalFile(QFINDTESTDATA("book.djvu"));
        auto single = QUrl::fromLocalFile(QFINDTESTDATA("single.djvu"));
        auto open = [&](const QUrl &url) {
            QVERIFY(QMetaObject::invokeMethod(window, "openBook", Q_ARG(QVariant, url)));
            QTRY_VERIFY(!reader.busy);
            QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        };
        open(book);
        QVERIFY(viewer());
        auto help = window->findChild<QObject *>("helpPanel");
        QVERIFY(help);
        const auto captureHelp = [&](const QString &name) {
            if (qEnvironmentVariableIsSet("READER_SCREENSHOTS")) {
                QTest::qWait(120);
                window->grabWindow().save(name + ".png");
            }
        };
        reader.setTheme(0);
        QVERIFY(QMetaObject::invokeMethod(window, "aboutReader"));
        QTRY_VERIFY(help->property("opened").toBool());
        QVERIFY(window->property("blocked").toBool());
        auto icon = visualChild(window->contentItem(), "aboutIcon");
        QVERIFY(icon);
        QTRY_COMPARE(icon->property("status").toInt(), 1);
        auto background = help->property("background").value<QObject *>();
        auto kit = window->property("kit").value<QObject *>();
        QVERIFY(kit && background);
        QVERIFY(help->property("modal").toBool());
        QCOMPARE(background->property("radius").toReal(), kit->property("dialogRadius").toReal());
        const auto light = background->property("color").value<QColor>();
        QCOMPARE(light, QColor("#ffffff"));
        captureHelp("about-light");
        reader.setTheme(1);
        QTRY_COMPARE(background->property("color").value<QColor>(), QColor("#202729"));
        QCOMPARE(background->property("color"), kit->property("paper"));
        QVERIFY(help->property("opened").toBool());
        captureHelp("about-dark");
        auto close = visualChild(window->contentItem(), "helpClose");
        QVERIFY(close);
        QTest::mouseClick(window, Qt::LeftButton, {}, close->mapToScene({15, 15}).toPoint());
        QTRY_VERIFY(!help->property("visible").toBool());
        const auto originalSize = window->size();
        window->resize(480, 500);
        QVERIFY(QMetaObject::invokeMethod(window, "shortcuts"));
        QTRY_VERIFY(help->property("opened").toBool());
        auto list = visualChild(window->contentItem(), "shortcutList");
        QVERIFY(list);
        QTRY_VERIFY(list->property("contentHeight").toReal() > list->height());
        captureHelp("keys-small");
        const auto closePosition = close->mapToScene(QPointF());
        QTest::keyClick(window, Qt::Key_End);
        QTRY_VERIFY(list->property("contentY").toReal() > 0);
        QCOMPARE(close->mapToScene(QPointF()), closePosition);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!window->property("blocked").toBool());
        QVERIFY(viewer());
        window->resize(originalSize);
        reader.setTheme(0);
        QVERIFY(QMetaObject::invokeMethod(window, "shortcuts"));
        QTRY_VERIFY(help->property("opened").toBool());
        QTRY_COMPARE(list->property("contentY").toReal(), 0);
        captureHelp("keys-light");
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!window->property("blocked").toBool());
        QVERIFY(viewer());
        auto picker = window->findChild<QObject *>("filePicker");
        QVERIFY(picker);
        QTest::keyClick(window, Qt::Key_O, Qt::ControlModifier);
        QTRY_VERIFY_WITH_TIMEOUT(picker->property("visible").toBool(), 1500);
        QVERIFY(QMetaObject::invokeMethod(picker, "reject"));
        QTRY_VERIFY(!picker->property("visible").toBool());
        window->requestActivate();
        QTRY_VERIFY(window->activeFocusItem());
        QVERIFY(viewer());
        viewer()->setProperty("temperature", 22);
        QVERIFY(QMetaObject::invokeMethod(viewer(), "jump", Q_ARG(QVariant, 1), Q_ARG(QVariant, .2),
                                          Q_ARG(QVariant, 0)));
        auto *beforeMenu = window->activeFocusItem();
        QTest::keyClick(window, Qt::Key_Alt);
        QTRY_VERIFY(file->property("visible").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY_WITH_TIMEOUT(!bar->isVisible(), 1000);
        QVERIFY(viewer());
        QCOMPARE(viewer()->property("page").toInt(), 1);
        QTRY_COMPARE(window->activeFocusItem(), beforeMenu);
        open(single);
        QCOMPARE(reader.book["total"].toInt(), 1);
        QCOMPARE(viewer()->property("temperature").toInt(), 0);
        open(book);
        QCOMPARE(reader.book["total"].toInt(), 3);
        QCOMPARE(viewer()->property("temperature").toInt(), 22);
        QCOMPARE(viewer()->property("page").toInt(), 1);
        QCOMPARE(reader.recent().size(), 2);
        auto recent = window->findChild<QObject *>("recentMenu");
        QVERIFY(recent);
        QTRY_COMPARE(recent->property("count").toInt(), 2);
        window->resize(480, 500);
        reader.setTheme(1);
        QTest::keyClick(window, Qt::Key_Alt);
        QTRY_VERIFY(file->property("visible").toBool());
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_VERIFY(viewMenu->property("visible").toBool());
        QTest::qWait(150);
        if (qEnvironmentVariableIsSet("READER_SCREENSHOTS"))
            window->grabWindow().save("view-menu.png");
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY_WITH_TIMEOUT(!bar->isVisible(), 1000);
        QTest::keyClick(window, Qt::Key_Alt);
        QTRY_VERIFY(file->property("visible").toBool());
        for (int i = 0; i < 2; ++i)
            QTest::keyClick(window, Qt::Key_Right);
        for (int i = 0; i < 5; ++i)
            QTest::keyClick(window, Qt::Key_Down);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_VERIFY_WITH_TIMEOUT(!bar->isVisible(), 1000);
        QTRY_VERIFY_WITH_TIMEOUT(window->findChild<QQuickItem *>("pageNumber")->hasActiveFocus(), 1000);
        viewer()->setProperty("playing", true);
        window->hide();
        QTRY_VERIFY(!viewer()->property("playing").toBool());
        auto commands = window->property("commands").value<QObject *>();
        QVERIFY(commands);
        QVERIFY(!commands->property("reading").toBool());
        QVERIFY(commands->property("available").toBool());
        window->show();
        QTRY_VERIFY(commands->property("reading").toBool());
        QVERIFY(QMetaObject::invokeMethod(viewer(), "openSettings"));
        QTRY_VERIFY(!commands->property("available").toBool());
        updates.startup();
        window->close();
        QTRY_VERIFY(commands->property("available").toBool());
        QVERIFY(!commands->property("reading").toBool());
        QTRY_COMPARE(updates.version(), "9.0.0");
        QTest::qWait(50);
        QVERIFY(!window->property("updatePanelVisible").toBool());
        QVERIFY(commands->property("available").toBool());
        window->show();
        QTRY_VERIFY(window->property("updatePanelVisible").toBool());
    }
    void progress() {
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        UpdatePreview preview(dir.path());
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&preview)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(QMetaObject::invokeMethod(window, "showUpdates"));
        auto bar = visualChild(window->contentItem(), "updateProgress");
        auto cancel = visualChild(window->contentItem(), "cancelDownload");
        auto scroll = visualChild(window->contentItem(), "notesScrollBar");
        auto status = visualChild(window->contentItem(), "updateStatus");
        QVERIFY(bar && cancel && scroll && status);
        auto action = visualChild(window->contentItem(), "updateAction");
        auto dismiss = visualChild(window->contentItem(), "updateDismiss");
        auto notes = visualChild(window->contentItem(), "releaseNotes");
        QVERIFY(action && dismiss && notes);
        QTRY_COMPARE(action->property("text").toString(), "Скачать и установить");
        for (auto problem : {"Installation", "Verification", "Restart"}) {
            preview.problem = problem;
            emit preview.previewChanged();
            QTRY_VERIFY(!notes->isVisible());
            QCOMPARE(dismiss->property("text").toString(), "Закрыть");
            QCOMPARE(action->property("text").toString(),
                     preview.problem == "Installation" ? "Скачать в браузере" : "Проверить ещё раз");
        }
        preview.problem.clear();
        emit preview.previewChanged();
        QTRY_VERIFY(notes->isVisible());
#ifdef Q_OS_WIN
        QVERIFY(bar->property("externalInstaller").toBool());
#else
        QVERIFY(!bar->property("externalInstaller").toBool());
#endif
        QTRY_VERIFY(!scroll->isVisible());
        auto value = [&] { return bar->property("value").toReal(); };
        for (int theme : {0, 1}) {
            reader.setTheme(theme);
            auto stage = [&](const QString &phase, int received, double target) {
                preview.current = phase;
                preview.received = received;
                emit preview.previewChanged();
                QTRY_COMPARE(bar->isVisible(), preview.active());
                QTRY_COMPARE(cancel->isVisible(), preview.active() && !preview.locked());
                QVERIFY(!bar->property("indeterminate").toBool());
                QVERIFY(!bar->property("label").toString().contains('%'));
                QTRY_VERIFY(value() + .0001 >= target);
                if (qEnvironmentVariableIsSet("READER_SCREENSHOTS") && !phase.isEmpty())
                    window->grabWindow().save(phase + QString::number(theme) + ".png");
            };
            stage("Downloading", 50, .35);
            QCOMPARE(value(), .35);
            stage("", 0, 0);
            QCOMPARE(value(), 0.);
            preview.message = "Загрузка отменена.";
            emit preview.previewChanged();
            QTRY_VERIFY(status->property("text").toString().contains(preview.message));
            QVERIFY(status->property("text").toString().contains(preview.offered()));
            preview.message.clear();
            emit preview.previewChanged();
            stage("Downloading", 100, .70);
            stage("Verifying", 100, .74);
            // Exercise both the native handoff and the in-app installation on every OS.
            bar->setProperty("externalInstaller", true);
            stage("Installing", 100, .75);
            QTest::qWait(250);
            QCOMPARE(value(), .75);
            stage("", 0, 0);
            bar->setProperty("externalInstaller", false);
            stage("Installing", 100, .75);
            QTRY_VERIFY(value() > .75);
            QVERIFY(value() < .95);
            stage("Restarting", 100, .95);
            QTRY_VERIFY(value() > .95);
            QVERIFY(value() < 1);
            stage("Complete", 100, 1);
            QCOMPARE(value(), 1.);
            stage("", 0, 0);
        }
    }
    void readingControls() {
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        ReleaseNetwork network;
        network.body = R"({"draft":false,"prerelease":false,"tag_name":"v1.0.0"})";
        Updates updates(dir.path(), &network);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        auto viewer = [&] { return window->findChild<QQuickItem *>("viewer"); };
        auto book = QUrl::fromLocalFile(QFINDTESTDATA("book.djvu"));
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        auto v = viewer();
        window->resize(960, 740);
        auto panel = window->findChild<QObject *>("readingPanel");
        QVERIFY(panel);
        QVERIFY(QMetaObject::invokeMethod(panel, "open"));
        QTRY_VERIFY(panel->property("opened").toBool());
        auto child = [&](const QString &name) { return visualChild(window->contentItem(), name); };
        auto theme = child("pageTheme");
        QVERIFY(theme);
        auto cover = child("coverToggle");
        QVERIFY(cover && !cover->isVisible());
        reader.setTheme(1);
        theme->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(v->property("tone").toInt(), 0);
        QVERIFY(window->property("night").toBool());
        reader.setTheme(0);
        theme->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(v->property("tone").toInt(), 1);
        QVERIFY(!window->property("night").toBool());
        auto layer = child("documentLayer");
        QVERIFY(layer);
        auto hint = child("layerHint");
        QVERIFY(hint && !hint->isVisible());
        QCOMPARE(theme->width(), layer->width());
        QCOMPARE(theme->mapToScene({0, 0}).x(), layer->mapToScene({0, 0}).x());
        QCOMPARE(theme->property("currentIndex").toInt(), 2);
        auto width = layer->width();
        layer->forceActiveFocus();
        for (int i = 0; i < 3; ++i)
            QTest::keyClick(window, Qt::Key_Down);
        QTRY_COMPARE(v->property("documentLayer").toInt(), 3);
        QTRY_VERIFY(v->property("layerMissing").toBool());
        QVERIFY(hint->isVisible());
        QCOMPARE(layer->width(), width);
        v->setProperty("brightness", 10);
        v->setProperty("contrast", 12);
        v->setProperty("temperature", -43);
        v->setProperty("gamma", 110);
        reader.setTheme(1);
        QTest::qWait(200);
        QCOMPARE(v->property("temperature").toInt(), -43);
        for (const auto &label : QStringList{"Цветовая температура", "Гамма", "Контраст", "Яркость"}) {
            auto reset = child("reset" + label);
            QVERIFY(reset && reset->isEnabled());
            auto content = reset->property("contentItem").value<QQuickItem *>();
            QVERIFY(content);
            QCOMPARE(content->x(), 8.);
            QCOMPARE(reset->width() - content->x() - content->width(), 8.);
            const auto before = content->mapToScene({0, 0});
            QTest::mouseMove(window, reset->mapToScene({10, 10}).toPoint());
            QTRY_VERIFY(reset->property("hovered").toBool());
            QCOMPARE(content->mapToScene({0, 0}), before);
            if (label == "Цветовая температура" && qEnvironmentVariableIsSet("READER_SCREENSHOTS"))
                window->grabWindow().save("adjustments.png");
            QTest::mouseClick(window, Qt::LeftButton, {}, reset->mapToScene({10, 10}).toPoint());
            QTRY_VERIFY(!reset->isEnabled());
            if (label == "Цветовая температура") {
                QCOMPARE(v->property("temperature").toInt(), 0);
                QCOMPARE(v->property("gamma").toInt(), 110);
                QCOMPARE(v->property("contrast").toInt(), 12);
                QCOMPARE(v->property("brightness").toInt(), 10);
            }
        }
        QCOMPARE(v->property("documentLayer").toInt(), 3);
        auto reset = child("resetBook");
        QVERIFY(reset);
        QTest::mouseClick(window, Qt::LeftButton, {}, reset->mapToScene({15, 15}).toPoint());
        QCOMPARE(v->property("documentLayer").toInt(), 0);
        QCOMPARE(layer->property("currentIndex").toInt(), 0);
        QCOMPARE(v->property("pageTheme").toInt(), 0);
        QCOMPARE(theme->property("currentIndex").toInt(), 0);
        QVERIFY(v->property("separateCover").toBool());
        QCOMPARE(v->property("gamma").toInt(), 100);
        QVERIFY(QMetaObject::invokeMethod(panel, "close"));
        QTRY_VERIFY(!panel->property("visible").toBool());

        QVariantList outline;
        for (int i = 0; i < 60; ++i) {
            const int page = i < 30 ? i * 5 + 2 : i == 30 ? 173 : 188 + (i - 31) * 5;
            outline.append(QVariantMap{{"page", page},
                                       {"title", QString("Раздел %1").arg(i)},
                                       {"depth", i == 30   ? 2
                                                 : i == 29 ? 1
                                                           : 0}});
        }
        auto data = reader.book;
        data["outline"] = outline;
        v->setProperty("book", data);
        auto toc = window->findChild<QObject *>("drawer");
        QVERIFY(toc);
        QVERIFY(QMetaObject::invokeMethod(toc, "open"));
        QTRY_VERIFY(toc->property("opened").toBool());
        QCOMPARE(toc->property("currentSection").toInt(), -1);
        auto reveal = [&](int page) {
            QVERIFY(QMetaObject::invokeMethod(toc, "reveal", Q_ARG(QVariant, page)));
        };
        reveal(147);
        QCOMPARE(toc->property("currentSection").toInt(), 29);
        auto chapters = child("chapterList");
        QVERIFY(chapters);
        QVERIFY(QMetaObject::invokeMethod(toc, "toggle", Q_ARG(QVariant, 29)));
        QCOMPARE(chapters->property("count").toInt(), 59);
        reveal(147);
        QCOMPARE(chapters->property("count").toInt(), 60);
        reveal(173);
        QCOMPARE(toc->property("currentSection").toInt(), 30);
        QVERIFY(QMetaObject::invokeMethod(toc, "toggle", Q_ARG(QVariant, 28)));
        reveal(177);
        QCOMPARE(toc->property("currentSection").toInt(), 30);
        QTRY_VERIFY(child("chapter30"));
        auto list = child("chapterList");
        QVERIFY(list);
        auto active = child("chapter30");
        QVERIFY(qAbs(active->mapToItem(list, {0, active->height() / 2}).y() - list->height() / 2) < 50);
        list->setProperty("contentY", list->property("originY"));
        QTest::qWait(100);
        QCOMPARE(list->property("contentY").toReal(), list->property("originY").toReal());
        reveal(1000);
        QCOMPARE(toc->property("currentSection").toInt(), 59);
        QCOMPARE(v->property("page").toInt(), 0);
        QVERIFY(QMetaObject::invokeMethod(toc, "close"));
        QTRY_VERIFY(!toc->property("visible").toBool());
        // Multiple nested headings may share the same starting page.
        for (int i = 0; i <= 30; ++i) {
            auto item = outline.at(i).toMap();
            item["page"] = 0;
            outline[i] = item;
        }
        data["outline"] = outline;
        v->setProperty("book", data);
        QVERIFY(QMetaObject::invokeMethod(toc, "open"));
        QTRY_VERIFY(toc->property("opened").toBool());
        QCOMPARE(toc->property("currentSection").toInt(), 30);
        QTRY_VERIFY(child("chapter30"));
        QVERIFY(list->property("contentY").toReal() > list->property("originY").toReal());
        if (qEnvironmentVariableIsSet("READER_SCREENSHOTS"))
            window->grabWindow().save("sections.png");
        auto closeContents = child("closeContents");
        QVERIFY(closeContents && closeContents->isVisible());
        QTest::mouseClick(window, Qt::LeftButton, {}, closeContents->mapToScene({15, 15}).toPoint());
        QTRY_VERIFY(!toc->property("visible").toBool());
        QCOMPARE(v->property("page").toInt(), 0);
    }
    void savedPageFit() {
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        ReleaseNetwork network;
        network.body = R"({"draft":false,"prerelease":false,"tag_name":"v9.0.0"})";
        Updates updates(dir.path(), &network);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        auto viewer = [&] { return window->findChild<QQuickItem *>("viewer"); };
        auto book = QUrl::fromLocalFile(QFINDTESTDATA("book.djvu"));
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        reader.save(1, .2, 1., 0.);
        reader.saveDisplay({{"mode", 0}, {"fitRatio", 1.5}});
        reader.back();
        QTRY_VERIFY(!viewer());
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        auto v = viewer();
        auto scroll = v->findChild<QQuickItem *>("scroll");
        QVERIFY(scroll);
        const double fitted = (scroll->height() - 12) / 1.5;
        QCOMPARE(v->property("sheetWidth").toDouble(), fitted);
        QCOMPARE(v->property("page").toInt(), 1);
        QVERIFY(QMetaObject::invokeMethod(window, "leave"));
        QTRY_VERIFY(!viewer());
        window->resize(960, 900);
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        QVERIFY(!reader.book.value("display").toMap().contains("fitRatio"));
        QCOMPARE(viewer()->property("sheetWidth").toDouble(), fitted);
        QCOMPARE(viewer()->property("page").toInt(), 1);

        // The last page of a three-page book used to share the two-column base.
        reader.save(2, 0., 2., 0.);
        reader.saveDisplay({{"mode", 2}, {"widthFit", true}});
        reader.back();
        QTRY_VERIFY(!viewer());
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        v = viewer();
        QCOMPARE(v->property("page").toInt(), 2);
        QCOMPARE(v->property("columns").toInt(), 1);
        QCOMPARE(v->property("rowWidth").toDouble(), v->property("available").toDouble());
        QTest::keyClick(window, Qt::Key_PageUp);
        QCOMPARE(v->property("columns").toInt(), 2);
        QCOMPARE(v->property("rowWidth").toDouble(), v->property("available").toDouble());
        // Wait for both asynchronous scans before closing the document.
        auto readyScans = [](auto &self, QQuickItem *item) -> int {
            if (item->property("source").toUrl().host() == QStringLiteral("pages"))
                return item->property("status").toInt() == 1;
            int ready = 0;
            for (auto child : item->childItems())
                ready += self(self, child);
            return ready;
        };
        scroll = v->findChild<QQuickItem *>("scroll");
        QVERIFY(scroll);
        QTRY_COMPARE(readyScans(readyScans, scroll), 2);
        QVERIFY(QMetaObject::invokeMethod(window, "leave"));
        QTRY_VERIFY(!viewer());
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        v = viewer();
        QCOMPARE(v->property("fitKind").toString(), QStringLiteral("width"));
        QVERIFY(!reader.book.value("display").toMap().contains("widthFit"));
        QTest::keyClick(window, Qt::Key_PageDown);
        QCOMPARE(v->property("rowWidth").toDouble(), v->property("available").toDouble());

        // A 1.1.12 page fit used 622 px as its height reference even on a large screen.
        reader.save(1, 0., 1.5, 0.);
        reader.saveDisplay({{"mode", 1}, {"fitKind", "page"}, {"fittedZoom", 1.5}});
        reader.back();
        QTRY_VERIFY(!viewer());
        window->resize(1800, 1051);
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        QTRY_COMPARE(window->height(), 1051);
        QCOMPARE(viewer()->property("rowHeight").toDouble(), 933.);
        QCOMPARE(viewer()->property("effectiveZoom").toDouble(), 1.);

        // Closing while the page fits must not overwrite the last scrolled position.
        auto resizePage = [&](int w, int h) {
            window->resize(w, h);
            QTRY_COMPARE(scroll->width(), double(w));
            QTRY_COMPARE(scroll->height(), double(h - 106));
        };
        v = viewer();
        scroll = v->findChild<QQuickItem *>("scroll");
        QVERIFY(scroll);
        resizePage(700, 1130);
        QVERIFY(QMetaObject::invokeMethod(v, "magnify", Q_ARG(QVariant, 1.5)));
        scroll->setProperty("contentX", 120.);
        scroll->setProperty("contentY", 310.);
        resizePage(1800, 2200);
        QCOMPARE(scroll->property("contentWidth").toDouble(), scroll->width());
        QCOMPARE(scroll->property("contentHeight").toDouble(), scroll->height());
        QTRY_COMPARE(readyScans(readyScans, scroll), 1);
        QVERIFY(QMetaObject::invokeMethod(window, "leave"));
        QTRY_VERIFY(!viewer());
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        scroll = viewer()->findChild<QQuickItem *>("scroll");
        QVERIFY(scroll);
        resizePage(700, 1130);
        QVERIFY(qAbs(scroll->property("contentY").toDouble() - 310.) < 1);
        QVERIFY(qAbs(scroll->property("contentX").toDouble() - 120.) < 1);
        resizePage(1800, 2200);
        QTest::keyClick(window, Qt::Key_PageDown);
        resizePage(700, 1130);
        QCOMPARE(viewer()->property("page").toInt(), 2);
        QCOMPARE(scroll->property("contentY").toDouble(), 0.);
        QCOMPARE(scroll->property("contentX").toDouble(), 0.);
    }
    void comfort() {
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        ReleaseNetwork network;
        network.body = R"({"draft":false,"prerelease":false,"tag_name":"v9.0.0"})";
        Updates updates(dir.path(), &network);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages", pages);
        engine.setInitialProperties(
            {{"reader", QVariant::fromValue(&reader)}, {"updates", QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        auto viewer = [&] { return window->findChild<QQuickItem *>("viewer"); };
        auto book = QUrl::fromLocalFile(QFINDTESTDATA("book.djvu"));
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        auto v = viewer();
        auto scroll = v->findChild<QQuickItem *>("scroll");
        QVERIFY(scroll);
        auto hints = QGuiApplication::styleHints();
        QSignalSpy changes(&reader, &Reader::systemDarkChanged);
        // Offscreen platforms may ignore color scheme overrides.
        const auto scheme = reader.systemDark() ? Qt::ColorScheme::Light : Qt::ColorScheme::Dark;
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
        hints->setColorScheme(scheme);
#endif
        if (changes.isEmpty())
            hints->colorSchemeChanged(scheme);
        QVERIFY(!changes.isEmpty());
        QCOMPARE(v->property("tone").toInt(), int(reader.systemDark()));
        for (int theme : {0, 1}) {
            reader.setTheme(theme);
            hints->colorSchemeChanged(scheme);
            QCOMPARE(v->property("tone").toInt(), theme);
        }
        reader.setTheme(2);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
        hints->unsetColorScheme();
#endif
        QCOMPARE(v->property("tone").toInt(), int(reader.systemDark()));
        auto click = [&](const QString &name) {
            auto button = visualChild(window->contentItem(), name);
            QVERIFY(button && button->isVisible());
            QTest::mouseClick(window, Qt::LeftButton, {}, button->mapToScene({12, 15}).toPoint());
        };
        auto header = v->findChild<QQuickItem *>("readingHeader");
        auto footer = v->findChild<QQuickItem *>("readingFooter");
        auto progress = v->findChild<QQuickItem *>("readingProgress");
        auto title = v->findChild<QQuickItem *>("fileName");
        auto infoButton = v->findChild<QQuickItem *>("infoButton");
        QVERIFY(header && footer && progress && title && infoButton);
        QVERIFY(!progress->isVisible());
        QCOMPARE(infoButton->x(), title->width() + 2);
        click("infoButton");
        auto properties = window->findChild<QObject *>("bookInfo");
        QVERIFY(properties);
        QTRY_VERIFY(properties->property("visible").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!properties->property("visible").toBool());
        const QPoint center(480, 370);
        QTest::mouseClick(window, Qt::LeftButton, {}, center);
        QTRY_VERIFY(!header->isVisible() && !footer->isVisible());
        QVERIFY(progress->isVisible());
        QCOMPARE(progress->height(), 2.);
        QCOMPARE(progress->y() + progress->height(), v->height());
        QCOMPARE(progress->width(), v->width() / 3);
        QVERIFY(progress->opacity() > 0 && progress->opacity() < 1);
        const auto hiddenSize = scroll->size();
        QTest::mouseMove(window, {480, 4});
        QTRY_VERIFY(header->isVisible() && !footer->isVisible());
        QVERIFY(progress->isVisible());
        QTest::mouseMove(window, {480, window->height() - 4});
        QTRY_VERIFY(!header->isVisible() && footer->isVisible());
        QVERIFY(!progress->isVisible());
        QCOMPARE(scroll->size(), hiddenSize);
        QTest::mouseMove(window, center);
        QTRY_VERIFY(!footer->isVisible());
        QVERIFY(progress->isVisible());
        QTest::mouseClick(window, Qt::LeftButton, {}, center);
        QTRY_VERIFY(header->isVisible() && footer->isVisible());
        QTest::keyClick(window, Qt::Key_F8);
        QVERIFY(!header->isVisible() && !footer->isVisible());
        QTest::keyClick(window, Qt::Key_F6);
        QVERIFY(header->isVisible() && footer->isVisible());
        QTest::keyClick(window, Qt::Key_F8);
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(header->isVisible() && footer->isVisible());
        QTest::keyClick(window, Qt::Key_0, Qt::ControlModifier);
        for (int n = 0; n < 6; ++n)
            QTest::keyClick(window, Qt::Key_Minus, Qt::ControlModifier);
        QCOMPARE(v->property("zoom").toDouble(), .5);
        QTest::keyClick(window, Qt::Key_End);
        QCOMPARE(v->property("page").toInt(), 2);
        auto fit = [&](const char *name) {
            auto action = window->findChild<QObject *>(name);
            QVERIFY(action && action->property("enabled").toBool());
            QVERIFY(QMetaObject::invokeMethod(action, "trigger"));
        };
        fit("fitPageAction");
        const double fitted = v->property("sheetWidth").toDouble();
        QVERIFY(fitted * 1.5 <= scroll->height());
        QTest::keyClick(window, Qt::Key_Minus, Qt::ControlModifier);
        QVERIFY(v->property("sheetWidth").toDouble() <= fitted);
        window->resize(960, 840);
        QTRY_COMPARE(v->property("sheetWidth").toDouble(), fitted);
        QCOMPARE(v->property("page").toInt(), 2);
        QTest::keyClick(window, Qt::Key_F8);
        QCOMPARE(v->property("page").toInt(), 2);
        QTest::keyClick(window, Qt::Key_F8);
        window->resize(960, 740);
        QTRY_VERIFY(qAbs(v->property("sheetWidth").toDouble() - fitted) < 1);
        QCOMPARE(v->property("page").toInt(), 2);
        auto checkFullscreenScale = [&] {
            const auto scale = v->property("effectiveZoom").toDouble();
            const auto currentPage = v->property("page").toInt();
            const auto size = window->size();
            QVERIFY(QMetaObject::invokeMethod(window, "toggleFull"));
            QTRY_VERIFY(v->property("full").toBool());
            QCOMPARE(v->property("effectiveZoom").toDouble(), scale);
            QCOMPARE(v->property("sheetWidth").toDouble(),
                     qMin(912., v->property("available").toDouble()) * scale);
            QCOMPARE(v->property("page").toInt(), currentPage);
            QVERIFY(QMetaObject::invokeMethod(window, "toggleFull"));
            QTRY_VERIFY(!v->property("full").toBool());
            window->resize(size);
            QTRY_COMPARE(v->property("effectiveZoom").toDouble(), scale);
            QCOMPARE(v->property("page").toInt(), currentPage);
        };
        QVERIFY(v->property("effectiveZoom").toDouble() < .5);
        checkFullscreenScale();
        QTest::keyClick(window, Qt::Key_Home);
        fit("fitWidthAction");
        QCOMPARE(v->property("effectiveZoom").toDouble(), 1.);
        checkFullscreenScale();
        for (int direction : {-1, 1}) {
            QVERIFY(QMetaObject::invokeMethod(v, "magnify", Q_ARG(QVariant, 1.37)));
            QTest::keyClick(window, direction > 0 ? Qt::Key_Equal : Qt::Key_Minus, Qt::ControlModifier);
            QCOMPARE(v->property("zoom").toDouble(), direction > 0 ? 1.5 : 1.25);
        }
        fit("fitWidthAction");
        for (double z : {1., 1.25, .75}) {
            if (z != 1.)
                QVERIFY(QMetaObject::invokeMethod(v, "magnify", Q_ARG(QVariant, z)));
            for (int w : {1780, 520, 960}) {
                window->resize(w, 740);
                QTRY_COMPARE(scroll->width(), double(w));
                QCOMPARE(v->property("effectiveZoom").toDouble(), z);
                const double expected = (w == 520 ? 508 : 912) * z;
                QCOMPARE(v->property("sheetWidth").toDouble(), expected);
                QCOMPARE(scroll->property("contentWidth").toDouble(), qMax(double(w), expected));
            }
        }
        window->resize(1800, 740);
        QTRY_COMPARE(scroll->width(), 1800.);
        fit("fitWidthAction");
        QCOMPARE(v->property("sheetWidth").toDouble(), 1752.);
        checkFullscreenScale();
        for (int n = 0; n < 5; ++n)
            QTest::keyClick(window, Qt::Key_Minus, Qt::ControlModifier);
        QCOMPARE(v->property("effectiveZoom").toDouble(), 1.);
        QCOMPARE(v->property("fittedZoom").toDouble(), 0.);
        QTest::keyClick(window, Qt::Key_Minus, Qt::ControlModifier);
        QVERIFY(v->property("effectiveZoom").toDouble() < 1.);
        QVERIFY(QMetaObject::invokeMethod(v, "magnify", Q_ARG(QVariant, .94)));
        checkFullscreenScale();
        click("zoomInButton");
        QCOMPARE(v->property("effectiveZoom").toDouble(), 1.);
        fit("fitWidthAction");
        QVERIFY(QMetaObject::invokeMethod(window, "toggleFull"));
        QTRY_VERIFY(v->property("full").toBool());
        QCOMPARE(qRound(v->property("effectiveZoom").toDouble() * 100), 192);
        for (int n = 0; n < 5; ++n)
            QTest::keyClick(window, Qt::Key_Minus, Qt::ControlModifier);
        QCOMPARE(v->property("effectiveZoom").toDouble(), 1.);
        QVERIFY(QMetaObject::invokeMethod(window, "toggleFull"));
        QTRY_VERIFY(!v->property("full").toBool());
        QCOMPARE(v->property("effectiveZoom").toDouble(), 1.);
        window->resize(960, 740);
        QTRY_COMPARE(scroll->width(), 960.);
        fit("fitWidthAction");
        QCOMPARE(v->property("zoom").toDouble(), 1.);
        QTest::keyClick(window, Qt::Key_Equal, Qt::ControlModifier);
        QVERIFY(v->property("zoom").toDouble() > 1.);
        scroll->setProperty("contentY", 350.);
        const QPointF pos(360, 300);
        for (double value : {1., 0.}) {
            QNativeGestureEvent gesture(Qt::SmartZoomNativeGesture, QPointingDevice::primaryPointingDevice(),
                                        2, pos, pos, pos, value, QPointF());
            QCoreApplication::sendEvent(window, &gesture);
            QCOMPARE(v->property("zoom").toDouble(), value == 1 ? 1. : 1.1);
        }
        QVERIFY(qAbs(scroll->property("contentY").toDouble() - 350) < 1);
        QTest::mouseDClick(window, Qt::LeftButton, {}, pos.toPoint());
        QTRY_COMPARE(v->property("zoom").toDouble(), 1.);
        QTest::qWait(QGuiApplication::styleHints()->mouseDoubleClickInterval() + 20);
        QTest::mouseDClick(window, Qt::LeftButton, {}, pos.toPoint());
        QTRY_COMPARE(v->property("zoom").toDouble(), 1.1);
        QVERIFY(qAbs(scroll->property("contentY").toDouble() - 350) < 1);
        QVERIFY(header->isVisible() && footer->isVisible());
        const int pointerY = qRound(pos.y() - scroll->y());
        auto anchor = [&] {
            return (scroll->property("contentY").toDouble() + pointerY) /
                   v->property("sheetWidth").toDouble();
        };
        const double before = anchor();
        QWheelEvent wheel(pos, window->mapToGlobal(pos.toPoint()), {}, QPoint(0, 120), Qt::NoButton,
                          Qt::ControlModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(window, &wheel);
        QVERIFY(v->property("zoom").toDouble() > 1.1);
        QVERIFY(qAbs(anchor() - before) < .002);
        QTest::keyClick(window, Qt::Key_0, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_Home);
        auto lens = visualChild(window->contentItem(), "lensButton");
        QVERIFY(lens);
        QCOMPARE(lens->property("glyph").toString(), QStringLiteral("loupe"));
        click("zoomInButton");
        QVERIFY(scroll->hasActiveFocus());
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(v->property("page").toInt(), 1);
        QTest::keyClick(window, Qt::Key_Home);
        QTest::keyClick(window, Qt::Key_0, Qt::ControlModifier);
        click("lensButton");
        QVERIFY(scroll->hasActiveFocus());
        QVERIFY(v->property("loupe").toBool());
        click("playButton");
        QVERIFY(scroll->hasActiveFocus());
        QVERIFY(!v->property("loupe").toBool() && v->property("playing").toBool());
        // Simulate a release response while the session is still restoring.
        reader.busy = true;
        emit reader.changed();
        updates.startup();
        QTRY_VERIFY(!updates.busy());
        QVERIFY(!window->property("updatePanelVisible").toBool());
        v->setProperty("ready", false);
        reader.busy = false;
        emit reader.changed();
        QTest::qWait(50);
        QVERIFY(!window->property("updatePanelVisible").toBool());
        v->setProperty("ready", true);
        QTRY_VERIFY(window->property("updatePanelVisible").toBool());
        QVERIFY(!updates.transferring());
        auto later = visualChild(window->contentItem(), "updateDismiss");
        QVERIFY(later);
        QCOMPARE(later->property("text").toString(), QStringLiteral("Позже"));
        QTest::mouseClick(window, Qt::LeftButton, {}, later->mapToScene({15, 15}).toPoint());
        QTRY_VERIFY(!window->property("updatePanelVisible").toBool());
        QVERIFY(viewer() && v->property("playing").toBool());
        QVERIFY(!updates.transferring());
        QCOMPARE(updates.version(), QStringLiteral("9.0.0"));
        QCOMPARE(network.requests, 1);
        QVERIFY(QMetaObject::invokeMethod(window, "showUpdates"));
        auto motion = v->findChild<QObject *>("autoScrollTimer");
        QVERIFY(motion && !motion->property("running").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!window->property("updatePanelVisible").toBool());
        QVERIFY(v->property("playing").toBool());
        QVERIFY(!updates.transferring());
        QCOMPARE(network.requests, 1);
        QVERIFY(QMetaObject::invokeMethod(v, "advance", Q_ARG(QVariant, 1000)));
        QVERIFY(scroll->property("contentY").toDouble() >= 40);
        v->setProperty("playing", false);
        // A wide screen has room for a full-height page or a two-page spread.
        auto portraits = reader.book;
        portraits["ratios"] = QVariantList{1.5, 1.5, 1.25};
        v->setProperty("book", portraits);
        for (int layout : {1, 2}) {
            window->resize(1800, 1130);
            QTRY_COMPARE(scroll->width(), 1800.);
            QTRY_COMPARE(scroll->height(), 1024.);
            QVERIFY(QMetaObject::invokeMethod(v, "configure", Q_ARG(QVariant, layout), Q_ARG(QVariant, 0),
                                              Q_ARG(QVariant, 1)));
            QVERIFY(QMetaObject::invokeMethod(v, "jump", Q_ARG(QVariant, 1), Q_ARG(QVariant, 0),
                                              Q_ARG(QVariant, 0)));
            QCOMPARE(v->property("columns").toInt(), layout);
            const double fittedHeight = scroll->height() - 12;
            QCOMPARE(v->property("rowHeight").toDouble(), fittedHeight);
            QTest::keyClick(window, Qt::Key_F8);
            QCOMPARE(v->property("rowHeight").toDouble(), fittedHeight);
            QTest::keyClick(window, Qt::Key_F8);
            window->resize(560, 1130);
            QTRY_COMPARE(scroll->width(), 560.);
            QCOMPARE(v->property("rowWidth").toDouble(), v->property("available").toDouble());
            QVERIFY(QMetaObject::invokeMethod(v, "magnify", Q_ARG(QVariant, 1.25)));
            window->resize(2200, 1800);
            QTRY_COMPARE(scroll->width(), 2200.);
            QCOMPARE(v->property("effectiveZoom").toDouble(), 1.25);
            QCOMPARE(v->property("sheetWidth").toDouble(), 912. * 1.25);
            // Stay at the bottom, or partway down the page, as the viewport grows and shrinks.
            window->resize(1800, 740);
            QTRY_COMPARE(scroll->width(), 1800.);
            QTRY_COMPARE(scroll->height(), 634.);
            QVERIFY(QMetaObject::invokeMethod(v, "magnify", Q_ARG(QVariant, 1.5)));
            auto limitY = [&] { return scroll->property("contentHeight").toDouble() - scroll->height(); };
            QVERIFY(limitY() > 0);
            scroll->setProperty("contentY", limitY());
            window->resize(1800, 1130);
            QTRY_COMPARE(scroll->height(), 1024.);
            QTRY_COMPARE(scroll->property("contentY").toDouble(), limitY());
            scroll->setProperty("contentY", limitY() * .4);
            window->resize(1800, 740);
            QTRY_COMPARE(scroll->height(), 634.);
            QTRY_VERIFY(qAbs(scroll->property("contentY").toDouble() - limitY() * .4) < 1);
            QCOMPARE(v->property("page").toInt(), 1);
        }
        v->setProperty("book", reader.book);
        QTest::keyClick(window, Qt::Key_Home);
        window->resize(960, 740);
        QTRY_COMPARE(scroll->width(), 960.);
        QVERIFY(QMetaObject::invokeMethod(v, "configure", Q_ARG(QVariant, 1), Q_ARG(QVariant, 0),
                                          Q_ARG(QVariant, 1)));
        for (int layout : {2, 1}) {
            QVERIFY(QMetaObject::invokeMethod(v, "configure", Q_ARG(QVariant, layout), Q_ARG(QVariant, 0),
                                              Q_ARG(QVariant, 4)));
            scroll->setProperty("contentY", scroll->property("contentHeight").toDouble() - scroll->height());
            scroll->setProperty("contentX", scroll->property("contentWidth").toDouble() - scroll->width());
            for (bool hidden : {true, false}) {
                QTest::keyClick(window, Qt::Key_F8);
                QCOMPARE(v->property("panelsHidden").toBool(), hidden);
                QTRY_COMPARE(scroll->property("contentY").toDouble(),
                             scroll->property("contentHeight").toDouble() - scroll->height());
                QCOMPARE(scroll->property("contentX").toDouble(),
                         scroll->property("contentWidth").toDouble() - scroll->width());
            }
        }
        window->resize(1440, 500);
        QTRY_COMPARE(scroll->width(), 1440.);
        fit("fitWidthAction");
        QCOMPARE(v->property("sheetWidth").toDouble(), v->property("available").toDouble());
        QTest::keyClick(window, Qt::Key_0, Qt::ControlModifier);
        window->resize(960, 740);
        QTRY_COMPARE(scroll->width(), 960.);
        // Keep width fitting across portraits of different aspect ratios.
        auto mixed = reader.book;
        mixed["ratios"] = QVariantList{2., 1.2, 1.5};
        v->setProperty("book", mixed);
        fit("fitWidthAction");
        QTest::keyClick(window, Qt::Key_PageDown);
        QCOMPARE(v->property("page").toInt(), 1);
        QCOMPARE(v->property("rowWidth").toDouble(), v->property("available").toDouble());
        QTest::keyClick(window, Qt::Key_PageUp);
        QCOMPARE(v->property("rowWidth").toDouble(), v->property("available").toDouble());
        v->setProperty("book", reader.book);
        // Fitting a single cover must not double the width of the following spread.
        QVERIFY(QMetaObject::invokeMethod(v, "configure", Q_ARG(QVariant, 2), Q_ARG(QVariant, 0),
                                          Q_ARG(QVariant, 1)));
        fit("fitWidthAction");
        for (auto key : {Qt::Key_PageDown, Qt::Key_PageUp}) {
            QTest::keyClick(window, key);
            QCOMPARE(v->property("columns").toInt(), key == Qt::Key_PageDown ? 2 : 1);
            QCOMPARE(v->property("rowWidth").toDouble(), v->property("available").toDouble());
        }
        for (bool separate : {false, true}) {
            QVERIFY(QMetaObject::invokeMethod(v, "changeCover", Q_ARG(QVariant, separate)));
            QCOMPARE(v->property("rowWidth").toDouble(), v->property("available").toDouble());
        }
        QVERIFY(QMetaObject::invokeMethod(v, "magnify", Q_ARG(QVariant, 1.25)));
        QTest::keyClick(window, Qt::Key_PageDown);
        QCOMPARE(v->property("effectiveZoom").toDouble(), 1.25);
        QTest::keyClick(window, Qt::Key_PageUp);
        QCOMPARE(v->property("effectiveZoom").toDouble(), 1.25);
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(v->property("page").toInt(), 1);
        QVERIFY(QMetaObject::invokeMethod(v, "configure", Q_ARG(QVariant, 2), Q_ARG(QVariant, 1),
                                          Q_ARG(QVariant, 1)));
        QCOMPARE(v->property("first").toInt(), 1);
        QCOMPARE(v->property("columns").toInt(), 2);
        QTest::keyClick(window, Qt::Key_PageUp);
        QCOMPARE(v->property("first").toInt(), 0);
        QCOMPARE(v->property("columns").toInt(), 1);
        QTest::keyClick(window, Qt::Key_PageDown);
        QCOMPARE(v->property("page").toInt(), 1);
        QVERIFY(QMetaObject::invokeMethod(v, "changeCover", Q_ARG(QVariant, false)));
        QCOMPARE(v->property("page").toInt(), 1);
        QCOMPARE(v->property("first").toInt(), 0);
        QTest::keyClick(window, Qt::Key_PageDown);
        QCOMPARE(v->property("first").toInt(), 2);
        QCOMPARE(v->property("columns").toInt(), 1);
        QTest::keyClick(window, Qt::Key_PageUp);
        QCOMPARE(v->property("first").toInt(), 0);
        QTest::keyClick(window, Qt::Key_PageDown);
        QCOMPARE(v->property("first").toInt(), 2);
        fit("fitWidthAction");
        QCOMPARE(v->property("sheetWidth").toDouble(), v->property("available").toDouble());
        QTest::keyClick(window, Qt::Key_0, Qt::ControlModifier);
        v->setProperty("playing", true);
        QVERIFY(QMetaObject::invokeMethod(v, "advance", Q_ARG(QVariant, 20000)));
        QVERIFY(!v->property("playing").toBool());
        reader.setTheme(2);
        v->setProperty("trim", true);
        v->setProperty("brightness", 12);
        v->setProperty("contrast", -10);
        v->setProperty("temperature", -35);
        v->setProperty("pageTheme", 2);
        v->setProperty("documentLayer", 1);
        v->setProperty("gamma", 112);
        v->setProperty("speed", 75);
        v->setProperty("loupe", true);
        QTest::mouseMove(window, {480, 360});
        QTest::qWait(250);
        if (qEnvironmentVariableIsSet("READER_SCREENSHOTS"))
            window->grabWindow().save("lens.png");
        QMetaObject::invokeMethod(window, "leave");
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        v = viewer();
        QCOMPARE(v->property("page").toInt(), 2);
        QCOMPARE(v->property("mode").toInt(), 2);
        QCOMPARE(v->property("turns").toInt(), 1);
        QVERIFY(!v->property("separateCover").toBool());
        QCOMPARE(v->property("pageTheme").toInt(), 2);
        QCOMPARE(v->property("tone").toInt(), 1);
        v->setProperty("pageTheme", 0);
        QCOMPARE(v->property("tone").toInt(), int(reader.systemDark()));
        QCOMPARE(v->property("brightness").toInt(), 12);
        QCOMPARE(v->property("contrast").toInt(), -10);
        QCOMPARE(v->property("temperature").toInt(), -35);
        QCOMPARE(v->property("documentLayer").toInt(), 1);
        QCOMPARE(v->property("gamma").toInt(), 112);
        QCOMPARE(v->property("speed").toInt(), 75);
        QVERIFY(v->property("trim").toBool());
        QVERIFY(!v->property("loupe").toBool());
        QVERIFY(!v->property("playing").toBool());
        window->resize(500, 660);
        auto fullButton = visualChild(window->contentItem(), "fullscreen");
        QVERIFY(fullButton);
        QTRY_VERIFY(fullButton->isVisible());
        QTRY_VERIFY(window->geometry().size() == QSize(500, 660));
        QTRY_VERIFY(fullButton->mapToScene({fullButton->width(), 0}).x() <= window->width());
        QTest::mouseClick(window, Qt::LeftButton, {}, fullButton->mapToScene({15, 15}).toPoint());
        QTRY_VERIFY(v->property("full").toBool());
        QVERIFY(!v->property("panelsHidden").toBool());
        auto idle = v->findChild<QObject *>("idlePanels");
        QVERIFY(idle);
        QCOMPARE(idle->property("interval").toInt(), 5000);
        QTest::mouseMove(window, {220, 240});
        QTRY_VERIFY(idle->property("running").toBool());
        QTest::keyClick(window, Qt::Key_F6);
        QTRY_VERIFY(!idle->property("running").toBool());
        auto restoredScroll = v->findChild<QQuickItem *>("scroll");
        QVERIFY(restoredScroll);
        restoredScroll->forceActiveFocus();
        QTRY_VERIFY(idle->property("running").toBool());
        idle->setProperty("interval", 150);
        QTRY_VERIFY(v->property("panelsHidden").toBool());
        idle->setProperty("interval", 5000);
        auto fullProgress = v->findChild<QQuickItem *>("readingProgress");
        QVERIFY(fullProgress && fullProgress->isVisible());
        QCOMPARE(fullProgress->width(), v->width());
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(!v->property("panelsHidden").toBool() && v->property("full").toBool());
#ifdef Q_OS_MACOS
        QVERIFY(fullButton->property("hint").toString().endsWith("⌃⌘F"));
        QTest::keyClick(window, Qt::Key_F11);
        QVERIFY(v->property("full").toBool());
        QTest::keyClick(window, Qt::Key_F, Qt::MetaModifier | Qt::ControlModifier);
#else
        QVERIFY(fullButton->property("hint").toString().endsWith("F11"));
        QTest::keyClick(window, Qt::Key_F11);
#endif
        QTRY_VERIFY(!v->property("full").toBool());
        QVERIFY(!idle->property("running").toBool());
#ifdef Q_OS_MACOS
        new WindowState(window, dir.path());
        QTest::keyClick(window, Qt::Key_M, Qt::ControlModifier);
        QTRY_COMPARE(window->visibility(), QWindow::Minimized);
        window->showNormal();
        QTRY_VERIFY(window->isActive());
        const int requests = network.requests;
        const int page = v->property("page").toInt();
        v->setProperty("playing", true);
        for (int i = 0; i < 3; ++i) {
            if (i == 1)
                QTest::keyClick(window, Qt::Key_W, Qt::ControlModifier | Qt::ShiftModifier);
            else
                window->close();
            QTRY_VERIFY(!window->isVisible());
            QVERIFY(!v->property("playing").toBool());
            emit qGuiApp->applicationStateChanged(Qt::ApplicationActive);
            QTRY_VERIFY(window->isVisible());
            QTRY_VERIFY(window->isActive());
            QCOMPARE(viewer(), v);
            QCOMPARE(v->property("page").toInt(), page);
            QCOMPARE(network.requests, requests);
        }
        QMetaObject::invokeMethod(window, "leave");
        QVERIFY(window->close());
        emit qGuiApp->applicationStateChanged(Qt::ApplicationActive);
        QVERIFY(window->isVisible() && !window->property("reading").toBool());
        QTRY_VERIFY(!viewer());
        QTRY_VERIFY(window->isActive());
        QTest::keyClick(window, Qt::Key_F, Qt::MetaModifier | Qt::ControlModifier);
        QTRY_COMPARE(window->visibility(), QWindow::FullScreen);
        QTest::keyClick(window, Qt::Key_F, Qt::MetaModifier | Qt::ControlModifier);
        QTRY_COMPARE(window->visibility(), QWindow::Windowed);
        QCOMPARE(network.requests, requests);
#endif
    }
};
QTEST_MAIN(Ui)
#include "ui.moc"
