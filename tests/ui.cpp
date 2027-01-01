#include "reader.h"
#include "localization.h"
#ifdef Q_OS_MACOS
#include "recentbooks.h"
#include <QFileOpenEvent>
#endif
#include "windowstate.h"
#include "updates.h"
#include "release_reply.h"
#include <QtTest>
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
    void flow() {
        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        auto pages = new Pages;
        Reader reader(dir.path(), pages);
        ReleaseNetwork network;
        network.body =
            R"({"draft":false,"prerelease":false,"tag_name":"v9.0.0","body":"- В библиотеке можно искать книги по названию и открывать их с сохранённой страницы.\n- В настройках чтения можно выбрать светлую, тёмную или системную тему.\n- Откройте свойства документа, чтобы узнать разрешение скана и проверить наличие текстового слоя.\n- Навигация теперь находится у шкалы прогресса. В книге без оглавления она переводит фокус на номер страницы.\n- Лупа и автопрокрутка доступны на верхней панели."})";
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
        QTest::mouseClick(window, Qt::LeftButton, {}, QPoint(65, 126));
        QTRY_COMPARE(viewer()->property("page").toInt(), destination);
        QTRY_VERIFY(!drawer->property("visible").toBool());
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
        QTRY_VERIFY(window->findChild<QQuickItem *>("pageNumber")->hasActiveFocus());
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
        QTRY_VERIFY(window->findChild<QQuickItem *>("pageNumber")->hasActiveFocus());
        QTest::keyClick(window, Qt::Key_Return);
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
        QTest::keyClick(window, Qt::Key_2, Qt::ControlModifier);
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
        QTest::keyClick(window, Qt::Key_1, Qt::ControlModifier);
        QCOMPARE(v->property("effectiveZoom").toDouble(), 1.);
        checkFullscreenScale();
        for (int direction : {-1, 1}) {
            QVERIFY(QMetaObject::invokeMethod(v, "magnify", Q_ARG(QVariant, 1.37)));
            QTest::keyClick(window, direction > 0 ? Qt::Key_Equal : Qt::Key_Minus, Qt::ControlModifier);
            QCOMPARE(v->property("zoom").toDouble(), direction > 0 ? 1.5 : 1.25);
        }
        QTest::keyClick(window, Qt::Key_1, Qt::ControlModifier);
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
        QTest::keyClick(window, Qt::Key_1, Qt::ControlModifier);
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
        QTest::keyClick(window, Qt::Key_1, Qt::ControlModifier);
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
        QTest::keyClick(window, Qt::Key_1, Qt::ControlModifier);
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
        QTest::keyClick(window, Qt::Key_1, Qt::ControlModifier);
        QCOMPARE(v->property("sheetWidth").toDouble(), v->property("available").toDouble());
        QTest::keyClick(window, Qt::Key_0, Qt::ControlModifier);
        window->resize(960, 740);
        QTRY_COMPARE(scroll->width(), 960.);
        // Keep width fitting across portraits of different aspect ratios.
        auto mixed = reader.book;
        mixed["ratios"] = QVariantList{2., 1.2, 1.5};
        v->setProperty("book", mixed);
        QTest::keyClick(window, Qt::Key_1, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_PageDown);
        QCOMPARE(v->property("page").toInt(), 1);
        QCOMPARE(v->property("rowWidth").toDouble(), v->property("available").toDouble());
        QTest::keyClick(window, Qt::Key_PageUp);
        QCOMPARE(v->property("rowWidth").toDouble(), v->property("available").toDouble());
        v->setProperty("book", reader.book);
        // Fitting a single cover must not double the width of the following spread.
        QVERIFY(QMetaObject::invokeMethod(v, "configure", Q_ARG(QVariant, 2), Q_ARG(QVariant, 0),
                                          Q_ARG(QVariant, 1)));
        QTest::keyClick(window, Qt::Key_1, Qt::ControlModifier);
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
        QTest::keyClick(window, Qt::Key_1, Qt::ControlModifier);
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
                QTest::keyClick(window, Qt::Key_W, Qt::ControlModifier);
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
