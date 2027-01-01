#include "reader.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QtConcurrent>
#include <QGuiApplication>
#include <QStyleHints>
#include <QNativeGestureEvent>
#include <utility>
#include <QClipboard>
#include <QDesktopServices>

static QString displayKey(const QString &path) {
    return "display/" + QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256).toHex();
}

static QString snapshotPath(const QSqlDatabase &db) {
    return QFileInfo(db.databaseName()).dir().filePath("books.before-v1.sqlite");
}

static QString initializeBooks(QSqlDatabase &db) {
    if (!db.open())
        return db.lastError().text();
    QSqlQuery query(db);
    if (!query.exec("PRAGMA user_version") || !query.next())
        return query.lastError().text();
    const int version = query.value(0).toInt();
    query.finish();
    if (version >= 1)
        return {};
    if (db.tables().contains("books")) {
        // VACUUM INTO also includes committed rows in SQLite's write-ahead log.
        QTemporaryDir temp(QFileInfo(db.databaseName()).dir().filePath("migration-XXXXXX"));
        if (!temp.isValid())
            return temp.errorString();
        const auto snapshot = temp.filePath("books.sqlite");
        query.prepare("VACUUM INTO ?");
        query.addBindValue(snapshot);
        if (!query.exec())
            return query.lastError().text();
        const auto destination = snapshotPath(db);
        QFile copy(snapshot);
        if ((QFile::exists(destination) && !QFile::remove(destination)) || !copy.rename(destination))
            return QCoreApplication::translate("Reader", "Не удалось создать резервную копию истории.");
    }
    if (!db.transaction())
        return db.lastError().text();
    if (!query.exec("CREATE TABLE IF NOT EXISTS books (path TEXT PRIMARY KEY,title TEXT,total INTEGER,"
                    "page INTEGER DEFAULT 0,fraction REAL DEFAULT 0,zoom REAL DEFAULT 1,"
                    "horizontal REAL DEFAULT 0,stamp INTEGER,cover TEXT)") ||
        !query.exec("CREATE INDEX IF NOT EXISTS books_by_date ON books(stamp DESC)") ||
        !query.exec("PRAGMA user_version=1")) {
        const auto message = query.lastError().text();
        db.rollback();
        return message;
    }
    if (!db.commit()) {
        const auto message = db.lastError().text();
        db.rollback();
        return message;
    }
    return {};
}

void Reader::saveDisplay(const QVariantMap &options) {
    if (book.isEmpty())
        return;
    sessionState["display"] = options;
    QLockFile lock(root + "/history.lock");
    if (privateBook || !lock.tryLock(1000) || !canRecord(historySession))
        return;
    auto key = displayKey(book["path"].toString());
    if (settings.value(key).toMap() != options) {
        settings.setValue(key, options);
        settings.sync();
    }
}

Reader::Reader(const QString &folder, Pages *pages)
    : root(folder), provider(pages), db(QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString())),
      settings(root + "/session.ini", QSettings::IniFormat) {
    fileWatch.onChange = [this] {
        fileChanged = true;
        emit changed();
    };
    restoreGuard.setSingleShot(true);
    connect(&restoreGuard, &QTimer::timeout, this, &Reader::finishRestore);
    connect(pages, &Pages::rendered, this, [this](int document, int page) {
        // Prefetching a neighbour does not prove that the restored page can be decoded.
        if (document == serial && page == restorePage && !restoreGuard.isActive())
            restoreGuard.start(5000);
    });
    removal.setSingleShot(true);
    removal.setTimerType(Qt::PreciseTimer);
    connect(&removal, &QTimer::timeout, this, [this] {
        finishRemoval();
        emit changed();
    });
    connect(pages, &Pages::cropReady, this, &Reader::cropReady);
    connect(pages, &Pages::layerMissing, this, &Reader::layerMissing);
    QDir().mkpath(root);
    // 0 and 1 retain explicit choices. The former sepia slot now follows the OS.
    db.setDatabaseName(root + "/books.sqlite");
    const bool existing = QFileInfo::exists(db.databaseName()) || QFileInfo::exists(settings.fileName());
    language = qBound(0, settings.value("language", existing ? 1 : 0).toInt(), 2);
    if (!settings.contains("language"))
        settings.setValue("language", language);
    const int columns = settings.value("thumbnailColumns").toInt();
    if (columns >= 1 && columns <= 3)
        thumbnailColumns = columns;
    startInLibrary = settings.value("startInLibrary", false).toBool();
    systemRecentEnabled = settings.value("systemRecentEnabled", true).toBool();
    // Older versions never wrote the default Light setting.
    const int legacy = settings.contains("dark") ? int(settings.value("dark").toBool())
                                                 : (QFileInfo::exists(db.databaseName()) ? 0 : 2);
    if (qobject_cast<QGuiApplication *>(QCoreApplication::instance()))
        connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this,
                &Reader::systemDarkChanged);
    theme = qBound(0, settings.value("theme", legacy).toInt(), 2);
    if (!settings.contains("theme"))
        settings.setValue("theme", theme);
    error = initializeBooks(db);
    if (!error.isEmpty())
        db.close();
}
Reader::~Reader() {
    if (cancellation)
        *cancellation = true;
    if (restorePage >= 0)
        finishRestore();
    finishRemoval();
    auto name = db.connectionName();
    db = {};
    QSqlDatabase::removeDatabase(name);
}
bool Reader::nativeMenus() const {
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    return QGuiApplication::platformName() == "cocoa";
#else
    return false;
#endif
}
bool Reader::systemDark() const {
    return qobject_cast<QGuiApplication *>(QCoreApplication::instance()) &&
           QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
}

void Reader::watchGestures(QObject *window) {
    if (window)
        window->installEventFilter(this);
}

bool Reader::eventFilter(QObject *, QEvent *event) {
    // A standalone Alt reveals the menu. Leave AltGr and modified shortcuts alone.
    if (event->type() == QEvent::FocusOut || event->type() == QEvent::MouseButtonPress ||
        (event->type() == QEvent::ShortcutOverride && static_cast<QKeyEvent *>(event)->key() != Qt::Key_Alt))
        altPressed = false;
    if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
        auto key = static_cast<QKeyEvent *>(event);
        if (!key->isAutoRepeat()) {
            bool standalone = key->key() == Qt::Key_Alt && !(key->modifiers() & ~Qt::AltModifier);
            if (event->type() == QEvent::KeyPress)
                altPressed = standalone;
            else if (std::exchange(altPressed, false) && standalone && !nativeMenus()) {
                emit menuRequested();
                return true;
            }
        }
    }
    if (event->type() == QEvent::NativeGesture) {
        const auto gesture = static_cast<QNativeGestureEvent *>(event);
        if (gesture->gestureType() == Qt::SmartZoomNativeGesture)
            emit smartZoom(gesture->position());
    }
    return false;
}

void Reader::search(const QString &term, bool matchCase, bool whole) {
    searchDelay.stop();
    searchDelay.disconnect(this);
    if (cancellation) {
        *cancellation = true;
        cancellation.reset();
    }
    const auto doc = current.lock();
    const auto query = term.simplified();
    if (!doc || query.isEmpty()) {
        if (results.state != "idle") {
            results = {"idle", {}};
            emit searchChanged();
        }
        return;
    }
    results = {"searching", {}};
    searchDelay.setSingleShot(true);
    connect(&searchDelay, &QTimer::timeout, this, [this, doc, query, matchCase, whole] {
        searchDelay.disconnect(this);
        const auto token = cancellation = std::make_shared<std::atomic_bool>(false);
        auto watcher = new QFutureWatcher<Document::SearchResult>(this);
        connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, token] {
            watcher->deleteLater();
            if (*token)
                return;
            results = watcher->result();
            cancellation.reset();
            emit searchChanged();
        });
        watcher->setFuture(QtConcurrent::run(
            [doc, token, query, matchCase, whole] { return doc->search(query, matchCase, whole, *token); }));
    });
    searchDelay.start(120);
    emit searchChanged();
}

void Reader::requestLinks(int page) {
    auto doc = current.lock();
    if (!doc || page < 0 || page >= doc->ratios.size() || linkQueue.contains(page))
        return;
    // Keep the in-flight request and favour the most recently visible pages.
    if (linkQueue.size() >= 64)
        linkQueue.removeAt(1);
    linkQueue.append(page);
    if (linkQueue.size() == 1)
        fetchLinks();
}

void Reader::fetchLinks() {
    auto doc = current.lock();
    if (!doc || linkQueue.isEmpty())
        return;
    const int page = linkQueue.first();
    auto watcher = new QFutureWatcher<QVariantList>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, doc, page] {
        watcher->deleteLater();
        if (current.lock() != doc)
            return;
        linkQueue.removeFirst();
        fetchLinks();
        emit linksReady(doc->serial, page, watcher->result());
    });
    watcher->setFuture(QtConcurrent::run([doc, page] { return doc->links(page); }));
}

void Reader::inspect(int page) {
    auto doc = current.lock();
    if (!doc || page < 0 || page >= doc->scans.size())
        return;
    auto watcher = new QFutureWatcher<QVariantMap>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, doc, page] {
        watcher->deleteLater();
        if (current.lock() == doc)
            emit inspected(page, watcher->result());
    });
    watcher->setFuture(QtConcurrent::run([doc, page] { return doc->properties(page); }));
}

void Reader::setThumbnailColumns(int value) {
    if (value < 1 || value > 3 || thumbnailColumns == value)
        return;
    thumbnailColumns = value;
    settings.setValue("thumbnailColumns", value);
    emit thumbnailColumnsChanged();
}

void Reader::setTheme(int value) {
    if (value < 0 || value > 2 || theme == value)
        return;
    theme = value;
    settings.setValue("theme", value);
    emit themeChanged();
}
bool Reader::pendingRemoval(const QString &path, qint64 stamp) const {
    const auto it = pending.constFind(path);
    return it != pending.cend() && it.value() == stamp;
}

QVariantList Reader::recent() const {
    QVariantList list;
    QSqlQuery q(db);
    q.setForwardOnly(true);
    if (q.exec("SELECT * FROM books ORDER BY stamp DESC")) {
        while (q.next()) {
            auto path = q.value("path").toString();
            if (pendingRemoval(path, q.value("stamp").toLongLong()))
                continue;
            QVariantMap row{{"missing", missing.contains(path)}};
            for (auto key : {"path", "title", "total", "page", "fraction", "zoom", "horizontal", "cover"})
                row[key] = q.value(key);
            row["url"] = QUrl::fromLocalFile(row["path"].toString());
            list.append(row);
        }
    }
    return list;
}
static QString hiddenKey(const QString &path) {
    return "hiddenRecent/" + displayKey(path.toCaseFolded());
}

void Reader::hideSystemRecent(const QString &path) {
    settings.setValue(hiddenKey(path), true);
}

// A second instance can start from the Jump List during the undo interval.
// The timestamp identifies the exact history row, and a crashed writer must
// not leave a permanent exclusion.
static QString pendingKey(const QString &path) {
    return "pendingRecent/" + displayKey(path);
}

QStringList Reader::recentPaths(int limit) {
    settings.sync();
    QStringList paths;
    if (limit <= 0 || !settings.value("systemRecentEnabled", true).toBool())
        return paths;
    // Avoid loading every cover and reading position or probing network volumes.
    QSqlQuery q(db);
    q.setForwardOnly(true);
    if (!q.exec("SELECT path,stamp FROM books ORDER BY stamp DESC"))
        return paths;
    while (paths.size() < limit && q.next()) {
        const auto path = q.value(0).toString();
        const auto stamp = q.value(1).toLongLong();
        bool excluded = pendingRemoval(path, stamp);
        settings.beginGroup(pendingKey(path));
        const auto owners = settings.childKeys();
        for (const auto &owner : owners) {
            const auto entry = settings.value(owner).toStringList();
            if (entry.size() != 2 || entry.last().toLongLong() <= QDateTime::currentMSecsSinceEpoch())
                settings.remove(owner);
            else if (entry.first().toLongLong() == stamp)
                excluded = true;
        }
        settings.endGroup();
        if (excluded)
            continue;
        if (!missing.contains(path) && QDir::isAbsolutePath(path) && !settings.contains(hiddenKey(path)))
            paths.append(path);
    }
    return paths;
}

bool Reader::english() const {
    if (language != 0)
        return language == 2;
    return systemEnglish(QLocale::system().uiLanguages());
}

bool Reader::systemEnglish(const QStringList &languages) {
    for (const auto &tag : languages) {
        const auto locale = QLocale(tag).language();
        if (locale == QLocale::Russian || locale == QLocale::English)
            return locale == QLocale::English;
    }
    return true;
}

void Reader::setLanguage(int value) {
    if (value < 0 || value > 2 || value == language)
        return;
    language = value;
    settings.setValue("language", value);
    emit languageChanged();
}

void Reader::setStartInLibrary(bool value) {
    if (startInLibrary == value)
        return;
    startInLibrary = value;
    settings.setValue("startInLibrary", value);
    emit startupChanged();
}

// An older window must not recreate settings or positions after another instance clears history.
bool Reader::canRecord(const QString &session) {
    settings.sync();
    return session == settings.value("historySession").toString();
}

void Reader::revokeSessions() {
    restoreGuard.stop();
    restorePage = -1;
    privateBook = !book.isEmpty();
    settings.remove("last");
    settings.setValue("historySession", QUuid::createUuid().toString(QUuid::WithoutBraces));
}

void Reader::refreshHistory() {
    settings.sync();
    const bool enabled = settings.value("systemRecentEnabled", true).toBool();
    // data_version changes only for commits by another connection.
    QSqlQuery query(db);
    if (db.isOpen() && query.exec("PRAGMA data_version") && query.next()) {
        const auto version = query.value(0).toLongLong();
        if (version == historyVersion && enabled == systemRecentEnabled)
            return;
        historyVersion = version;
        query.finish();
    }
    systemRecentEnabled = enabled;
    if (!book.isEmpty() && historySession != settings.value("historySession").toString())
        privateBook = true;
    emit changed();
}

void Reader::setSystemRecentEnabled(bool value) {
    if (systemRecentEnabled == value)
        return;
    systemRecentEnabled = value;
    settings.setValue("systemRecentEnabled", value);
    settings.sync();
    emit changed();
}

bool Reader::hasHistory() const {
    if (QFile::exists(snapshotPath(db)) || settings.contains("last") ||
        settings.contains("pendingCoverRemoval"))
        return true;
    QSqlQuery query(db);
    return query.exec("SELECT 1 FROM books LIMIT 1") && query.next();
}

void Reader::resume() {
    if (startInLibrary || busy || !book.isEmpty() || !db.isOpen())
        return;
    QLockFile lock(root + "/history.lock");
    if (!lock.tryLock(1000))
        return;
    settings.sync();
    historySession = settings.value("historySession").toString();
    const auto path = settings.value("last").toString();
    if (path.isEmpty())
        return;
    // Consume the resume token before decoding. A crash during opening or
    // initial rendering must leave the next launch at the library.
    settings.remove("last");
    settings.sync();
    QSqlQuery check(db);
    check.prepare("SELECT 1 FROM books WHERE path=?");
    check.addBindValue(path);
    if (settings.status() != QSettings::NoError || !check.exec() || !check.next())
        return;
    check.finish();
    lock.unlock();
    load(QUrl::fromLocalFile(path), {}, OpenMode::Restore);
}

void Reader::finishRestore() {
    restorePage = -1;
    QLockFile lock(root + "/history.lock");
    if (!book.isEmpty() && !privateBook && lock.tryLock(1000) && canRecord(historySession) &&
        !settings.contains("last")) {
        settings.setValue("last", book.value("path"));
        settings.sync();
    }
}

void Reader::clearResume() {
    // A second instance may be reading a different book. A private window
    // must not discard that instance's normal session.
    if (!book.isEmpty() && !privateBook && canRecord(historySession) &&
        settings.value("last") == book.value("path"))
        settings.remove("last");
}

void Reader::openPrivate(const QUrl &url) {
    load(url, {}, OpenMode::Private);
}

void Reader::dismissFileChange() {
    if (fileChanged) {
        fileChanged = false;
        emit changed();
    }
}

void Reader::reload() {
    if (busy || book.isEmpty())
        return;
    fileChanged = false;
    load(book.value("url").toUrl(), {}, OpenMode::Reload);
}

void Reader::open(const QUrl &url) {
    relocate(url, {});
}

static QString coverPath(const QString &root, const QString &path) {
    return root + "/" + QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256).toHex() + ".png";
}

// Retain only the generated thumbnail name if removal fails after a move or a forget.
static void removeCover(QSettings &settings, const QString &cover) {
    if (!QFile::exists(cover) || QFile::remove(cover))
        return;
    auto pending = settings.value("pendingCoverRemoval").toStringList();
    const auto name = QFileInfo(cover).fileName();
    if (!pending.contains(name)) {
        pending.append(name);
        settings.setValue("pendingCoverRemoval", pending);
    }
}

bool Reader::clearHistory() {
    QLockFile lock(root + "/history.lock");
    if (busy || !lock.tryLock(1000) || !db.transaction())
        return false;
    QSqlQuery query(db);
    if (!query.exec("SELECT path FROM books")) {
        db.rollback();
        return false;
    }
    settings.sync();
    QStringList covers;
    const auto pendingCovers = settings.value("pendingCoverRemoval").toStringList();
    static const QRegularExpression generatedCover(QStringLiteral("^[0-9a-f]{64}[.]png$"));
    for (const auto &name : pendingCovers) {
        if (generatedCover.match(name).hasMatch())
            covers.append(QDir(root).filePath(name));
    }
    while (query.next())
        covers.append(coverPath(root, query.value(0).toString()));
    query.finish();
    // Keep the database rows available for a retry if a thumbnail is locked.
    for (const auto &cover : std::as_const(covers)) {
        if (QFile::exists(cover) && !QFile::remove(cover)) {
            db.rollback();
            return false;
        }
    }
    const auto snapshot = snapshotPath(db);
    if (!query.exec("DELETE FROM books") || (QFile::exists(snapshot) && !QFile::remove(snapshot)) ||
        !db.commit()) {
        db.rollback();
        return false;
    }
    revokeSessions();
    removal.stop();
    pending.clear();
    missing.clear();
    for (const auto key : {"display", "hash", "hiddenRecent", "pendingRecent", "pendingCoverRemoval"})
        settings.remove(key);
    settings.sync();
    const bool success = settings.status() == QSettings::NoError;
    lock.unlock();
    emit changed();
    return success;
}

bool Reader::record(const Document &doc, const QString &previous) {
    const bool moving = !previous.isEmpty() && previous != doc.path;
    if (!previous.isEmpty()) {
        const auto expected = settings.value("hash/" + displayKey(previous)).toByteArray();
        // Pre-1.1.9 entries have only the cover and page count.
        if (expected.isEmpty()) {
            QSqlQuery check(db);
            check.prepare("SELECT total FROM books WHERE path=?");
            check.addBindValue(previous);
            if (!check.exec() || !check.next() || check.value(0).toInt() != doc.ratios.size() ||
                QImage(coverPath(root, previous)).convertToFormat(QImage::Format_RGB32) !=
                    doc.cover.convertToFormat(QImage::Format_RGB32))
                return false;
        } else if (expected != doc.fingerprint)
            return false;
    }
    const auto cover = coverPath(root, doc.path);
    if (!db.transaction())
        return false;
    QSqlQuery q(db);
    // Only finalize a pending deletion when this particular file reopens successfully.
    bool reset = false;
    if (!moving && pending.contains(doc.path)) {
        q.prepare("DELETE FROM books WHERE path=? AND stamp=?");
        q.addBindValue(doc.path);
        q.addBindValue(pending.value(doc.path));
        if (!q.exec()) {
            db.rollback();
            return false;
        }
        reset = q.numRowsAffected() == 1;
    }
    if (moving) {
        q.prepare("UPDATE OR REPLACE books SET path=? WHERE path=?");
        q.addBindValue(doc.path);
        q.addBindValue(previous);
        if (!q.exec() || q.numRowsAffected() != 1) {
            db.rollback();
            return false;
        }
    }
    q.prepare("INSERT INTO books(path,title,total,stamp,cover) VALUES(?,?,?,?,?) "
              "ON CONFLICT(path) DO UPDATE SET stamp=max(stamp+1,excluded.stamp),total=excluded.total,"
              "title=excluded.title,cover=excluded.cover,page=min(page,excluded.total-1)");
    q.addBindValue(doc.path);
    q.addBindValue(doc.title);
    q.addBindValue(doc.ratios.size());
    q.addBindValue(QDateTime::currentMSecsSinceEpoch());
    q.addBindValue(QUrl::fromLocalFile(cover).toString());
    if (!q.exec() || !db.commit()) {
        db.rollback();
        return false;
    }
    pending.remove(doc.path);
    settings.remove(pendingKey(doc.path) + "/" + removalOwner);
    if (pending.isEmpty())
        removal.stop();
    if (reset)
        settings.remove(displayKey(doc.path));
    doc.cover.save(cover);
    if (moving) {
        settings.setValue(displayKey(doc.path), settings.value(displayKey(previous)).toMap());
        settings.remove(displayKey(previous));
        settings.remove(hiddenKey(previous));
        settings.remove("hash/" + displayKey(previous));
        removeCover(settings, coverPath(root, previous));
        missing.remove(previous);
    }
    missing.remove(doc.path);
    settings.setValue("hash/" + displayKey(doc.path), doc.fingerprint);
    return true;
}

void Reader::relocate(const QUrl &url, const QString &previous) {
    load(url, previous, OpenMode::Normal);
}

QVariantMap Reader::savedState(const QString &path) const {
    QVariantMap state{
        {"page", 0}, {"fraction", 0.}, {"zoom", 1.}, {"horizontal", 0.}, {"display", QVariantMap{}}};
    QSqlQuery q(db);
    q.prepare("SELECT page,fraction,zoom,horizontal,stamp FROM books WHERE path=?");
    q.addBindValue(path);
    if (q.exec() && q.next() && !pendingRemoval(path, q.value("stamp").toLongLong())) {
        for (const auto key : {"page", "fraction", "zoom", "horizontal"})
            state[key] = q.value(key);
        state["display"] = settings.value(displayKey(path)).toMap();
    }
    return state;
}

void Reader::activate(const std::shared_ptr<Document> &doc, OpenMode mode, bool transient) {
    restoreGuard.stop();
    restorePage = -1;
    if (transient)
        clearResume();
    privateBook = transient;
    if (mode != OpenMode::Reload)
        sessionState = savedState(doc->path);
    sessionState["page"] = qBound(0, sessionState.value("page").toInt(), int(doc->ratios.size()) - 1);
    book = sessionState;
    book["path"] = doc->path;
    book["url"] = QUrl::fromLocalFile(doc->path);
    book["title"] = doc->title;
    if (!transient)
        book["cover"] = QUrl::fromLocalFile(coverPath(root, doc->path)).toString();
    book["total"] = doc->ratios.size();
    book["outline"] = doc->outline;
    book["ratios"] = doc->ratios;
    book["labels"] = doc->labels;
    doc->serial = ++serial;
    book["serial"] = serial;
    // Keep notifications that arrived while the replacement was being decoded.
    if (mode != OpenMode::Reload) {
        fileChanged = false;
        fileWatch.watch(doc->path, doc->revision);
    }
    current = doc;
    provider->setDocument(doc);
    linkQueue.clear();
    search({}, false, false);
    if (transient)
        return;
    if (mode == OpenMode::Restore)
        restorePage = book.value("page").toInt();
    else
        settings.setValue("last", doc->path);
}

void Reader::load(const QUrl &url, const QString &previous, OpenMode mode) {
    if (busy)
        return;
    settings.sync();
    const auto session = (mode == OpenMode::Reload || mode == OpenMode::Restore)
                             ? historySession
                             : settings.value("historySession").toString();
    const bool ephemeral = mode == OpenMode::Private || (mode == OpenMode::Reload && privateBook);
    busy = true;
    error.clear();
    emit changed();
    auto watcher = new QFutureWatcher<std::shared_ptr<Document>>(this);
    connect(watcher, &QFutureWatcherBase::finished, this,
            [this, watcher, url, previous, mode, ephemeral, session] {
                const bool transient = ephemeral || !canRecord(session);
                auto doc = watcher->result();
                watcher->deleteLater();
                busy = false;
                error = doc->error;
                if (!error.isEmpty() && doc->path.isEmpty() && url.isLocalFile()) {
                    const QFileInfo file(url.toLocalFile());
                    QSqlQuery check(db);
                    check.prepare("SELECT 1 FROM books WHERE path=?");
                    check.addBindValue(file.absoluteFilePath());
                    if (!transient && mode != OpenMode::Reload && check.exec() && check.next() &&
                        !pending.contains(file.absoluteFilePath())) {
                        missing.insert(file.absoluteFilePath());
                        if (book.isEmpty())
                            error.clear();
                    } else {
                        error =
                            QCoreApplication::translate("Reader", "Не удалось открыть «%1»\nФайл недоступен")
                                .arg(file.fileName().simplified());
                    }
                } else if (!error.isEmpty() && url.isLocalFile()) {
                    error = QCoreApplication::translate("Reader", "Не удалось открыть «%1»\n%2")
                                .arg(doc->title.simplified(), error);
                } else if (error.isEmpty()) {
                    // Never hold the history lock while calling into the viewer. It can
                    // persist the previous book or synchronously trigger another window.
                    QLockFile lock(root + "/history.lock");
                    bool skipHistory = transient;
                    if (!skipHistory && lock.tryLock(1000))
                        skipHistory = !canRecord(session);
                    if (!skipHistory && (!lock.isLocked() || !record(*doc, previous)))
                        error = previous.isEmpty()
                                    ? QCoreApplication::translate("Reader",
                                                                  "Не удалось сохранить книгу в истории.")
                                    : QCoreApplication::translate(
                                          "Reader", "Не удалось восстановить книгу. Выберите тот же файл.");
                    else {
                        if (!skipHistory && mode == OpenMode::Normal)
                            settings.remove(hiddenKey(doc->path));
                        if (lock.isLocked()) {
                            settings.sync();
                            lock.unlock();
                        }
                        if (!book.isEmpty())
                            emit replacingBook(previous.isEmpty() || previous == doc->path ||
                                               book.value("path") != doc->path);
                        skipHistory = skipHistory || !lock.tryLock(1000) || !canRecord(session);
                        activate(doc, mode, skipHistory);
                        historySession = session;
                        settings.sync();
                    }
                }
                settings.sync();
                emit changed();
            });
    watcher->setFuture(QtConcurrent::run(Document::open, url));
}
void Reader::save(int page, double fraction, double zoom, double horizontal) {
    if (book.isEmpty() || page < 0 || page >= book["total"].toInt())
        return;
    sessionState["page"] = page;
    sessionState["fraction"] = qBound(0., fraction, 1.);
    sessionState["zoom"] = qBound(.5, zoom, 4.);
    sessionState["horizontal"] = qBound(0., horizontal, 1.);
    if (privateBook || !canRecord(historySession))
        return;
    QSqlQuery q(db);
    q.prepare("UPDATE books SET page=min(?,total-1),fraction=?,zoom=?,horizontal=? WHERE path=?");
    q.addBindValue(page);
    q.addBindValue(sessionState.value("fraction"));
    q.addBindValue(sessionState.value("zoom"));
    q.addBindValue(sessionState.value("horizontal"));
    q.addBindValue(book["path"]);
    if (!q.exec())
        qWarning() << q.lastError();
}
void Reader::back() {
    restoreGuard.stop();
    restorePage = -1;
    fileWatch.watch({});
    clearResume();
    sessionState.clear();
    fileChanged = false;
    privateBook = false;
    error.clear();
    settings.sync();
    current.reset();
    linkQueue.clear();
    search({}, false, false);
    book.clear();
    provider->setDocument({});
    emit changed();
}
void Reader::forget(const QString &path) {
    if (busy || !book.isEmpty())
        return;
    QSqlQuery check(db);
    check.prepare("SELECT stamp FROM books WHERE path=?");
    check.addBindValue(path);
    if (!check.exec() || !check.next())
        return;
    pending.insert(path, check.value(0).toLongLong());
    constexpr int undoMs = 6000;
    const auto expiry = QString::number(QDateTime::currentMSecsSinceEpoch() + undoMs);
    for (auto it = pending.cbegin(); it != pending.cend(); ++it)
        settings.setValue(pendingKey(it.key()) + "/" + removalOwner,
                          QStringList{QString::number(it.value()), expiry});
    settings.sync();
    removal.start(undoMs);
    emit changed();
}

void Reader::undoForget() {
    removal.stop();
    for (auto it = pending.cbegin(); it != pending.cend(); ++it)
        settings.remove(pendingKey(it.key()) + "/" + removalOwner);
    settings.sync();
    pending.clear();
    emit changed();
}

void Reader::finishRemoval() {
    removal.stop();
    for (auto it = pending.cbegin(); it != pending.cend(); ++it) {
        const auto &path = it.key();
        QSqlQuery q(db);
        q.prepare("DELETE FROM books WHERE path=? AND stamp=?");
        q.addBindValue(path);
        q.addBindValue(it.value());
        if (q.exec() && q.numRowsAffected() == 1) {
            settings.remove(displayKey(path));
            settings.remove(hiddenKey(path));
            settings.remove("hash/" + displayKey(path));
            removeCover(settings, coverPath(root, path));
            if (settings.value("last").toString() == path)
                settings.remove("last");
            missing.remove(path);
        }
        settings.remove(pendingKey(path) + "/" + removalOwner);
    }
    if (!pending.isEmpty())
        settings.sync();
    pending.clear();
}

void Reader::pasteFile() {
    if (busy || !book.isEmpty())
        return;
    const auto *mime = QGuiApplication::clipboard()->mimeData();
    if (!mime)
        return;
    const auto urls = mime->urls();
    for (const auto &url : urls) {
        const auto suffix = QFileInfo(url.toLocalFile()).suffix().toLower();
        if (url.isLocalFile() && (suffix == "djvu" || suffix == "djv")) {
            open(url);
            return;
        }
    }
}

void Reader::copyPath() {
    if (!book.isEmpty())
        QGuiApplication::clipboard()->setText(QDir::toNativeSeparators(book.value("path").toString()));
}

bool Reader::reveal(const QString &path) {
    if (!QFileInfo(path).isFile())
        return false;
#ifdef Q_OS_MACOS
    if (QProcess::startDetached("/usr/bin/open", {"-R", path}))
        return true;
#elif defined(Q_OS_WIN)
    if (QProcess::startDetached(qEnvironmentVariable("SystemRoot") + "/explorer.exe",
                                {"/select,", QDir::toNativeSeparators(path)}))
        return true;
#else
    const auto uri = QUrl::fromLocalFile(path).toEncoded().replace(",", "%2C");
    const auto folder = QUrl::fromLocalFile(QFileInfo(path).absolutePath());
    auto reply = new QFutureWatcher<bool>(this);
    connect(reply, &QFutureWatcherBase::finished, this, [reply, folder] {
        if (!reply->result())
            QDesktopServices::openUrl(folder);
        reply->deleteLater();
    });
    reply->setFuture(QtConcurrent::run([uri] {
        return QProcess::execute("/usr/bin/dbus-send",
                                 {"--session", "--print-reply", "--reply-timeout=3000",
                                  "--dest=org.freedesktop.FileManager1", "/org/freedesktop/FileManager1",
                                  "org.freedesktop.FileManager1.ShowItems",
                                  "array:string:" + QString::fromLatin1(uri), "string:"}) == 0;
    }));
    return true;
#endif
#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
    return QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
#endif
}
