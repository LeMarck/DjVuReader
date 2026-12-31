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

void Reader::saveDisplay(const QVariantMap &options) {
    if (book.isEmpty())
        return;
    auto key = displayKey(book["path"].toString());
    if (settings.value(key).toMap() != options)
        settings.setValue(key, options);
}

Reader::Reader(const QString &folder, Pages *pages)
    : root(folder), provider(pages), db(QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString())),
      settings(root + "/session.ini", QSettings::IniFormat) {
    removal.setSingleShot(true);
    removal.setTimerType(Qt::PreciseTimer);
    connect(&removal, &QTimer::timeout, this, [this] {
        finishRemoval();
        emit changed();
    });
    connect(pages, &Pages::layerMissing, this, &Reader::layerMissing);
    QDir().mkpath(root);
    // 0 and 1 retain explicit choices. The former sepia slot now follows the OS.
    db.setDatabaseName(root + "/books.sqlite");
    const bool existing = QFileInfo::exists(db.databaseName()) || QFileInfo::exists(settings.fileName());
    language = qBound(0, settings.value("language", existing ? 1 : 0).toInt(), 2);
    if (!settings.contains("language"))
        settings.setValue("language", language);
    startInLibrary = settings.value("startInLibrary", false).toBool();
    // Older versions never wrote the default Light setting.
    const int legacy = settings.contains("dark") ? int(settings.value("dark").toBool())
                                                 : (QFileInfo::exists(db.databaseName()) ? 0 : 2);
    if (qobject_cast<QGuiApplication *>(QCoreApplication::instance()))
        connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this,
                &Reader::systemDarkChanged);
    theme = qBound(0, settings.value("theme", legacy).toInt(), 2);
    if (!settings.contains("theme"))
        settings.setValue("theme", theme);
    if (!db.open())
        error = db.lastError().text();
    else {
        QSqlQuery create(db);
        if (!create.exec("CREATE TABLE IF NOT EXISTS books (path TEXT PRIMARY KEY,title TEXT,total INTEGER,"
                         "page INTEGER DEFAULT 0,fraction REAL DEFAULT 0,zoom REAL DEFAULT 1,"
                         "horizontal REAL DEFAULT 0,stamp INTEGER,cover TEXT)"))
            error = create.lastError().text();
    }
}
Reader::~Reader() {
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
    if (limit <= 0)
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
        if (!excluded && !missing.contains(path) && QDir::isAbsolutePath(path) &&
            !settings.contains(hiddenKey(path)))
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

void Reader::resume() {
    if (startInLibrary)
        return;
    auto path = settings.value("last").toString();
    if (!path.isEmpty())
        load(QUrl::fromLocalFile(path), {}, true);
}
void Reader::open(const QUrl &url) {
    relocate(url, {});
}

static QString coverPath(const QString &root, const QString &path) {
    return root + "/" + QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256).toHex() + ".png";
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
        QFile::remove(coverPath(root, previous));
        missing.remove(previous);
    }
    missing.remove(doc.path);
    settings.setValue("hash/" + displayKey(doc.path), doc.fingerprint);
    return true;
}

void Reader::relocate(const QUrl &url, const QString &previous) {
    load(url, previous, false);
}

void Reader::load(const QUrl &url, const QString &previous, bool restoring) {
    if (busy)
        return;
    busy = true;
    error.clear();
    emit changed();
    auto watcher = new QFutureWatcher<std::shared_ptr<Document>>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, url, previous, restoring] {
        auto doc = watcher->result();
        watcher->deleteLater();
        busy = false;
        if (book.isEmpty())
            settings.remove("last");
        error = doc->error;
        if (!error.isEmpty() && doc->path.isEmpty() && url.isLocalFile()) {
            const QFileInfo file(url.toLocalFile());
            QSqlQuery check(db);
            check.prepare("SELECT 1 FROM books WHERE path=?");
            check.addBindValue(file.absoluteFilePath());
            if (check.exec() && check.next() && !pending.contains(file.absoluteFilePath())) {
                missing.insert(file.absoluteFilePath());
                if (book.isEmpty())
                    error.clear();
            } else {
                error = QCoreApplication::translate("Reader", "Не удалось открыть «%1»\nФайл недоступен")
                            .arg(file.fileName().simplified());
            }
        } else if (!error.isEmpty() && url.isLocalFile()) {
            error = QCoreApplication::translate("Reader", "Не удалось открыть «%1»\n%2")
                        .arg(doc->title.simplified(), error);
        } else if (error.isEmpty()) {
            if (!record(*doc, previous))
                error = previous.isEmpty()
                            ? QCoreApplication::translate("Reader", "Не удалось сохранить книгу в истории.")
                            : QCoreApplication::translate(
                                  "Reader", "Не удалось восстановить книгу. Выберите тот же файл.");
            else {
                if (!restoring)
                    settings.remove(hiddenKey(doc->path));
                if (!book.isEmpty())
                    emit replacingBook(previous.isEmpty() || previous == doc->path ||
                                       book.value("path") != doc->path);
                for (const auto &row : recent()) {
                    if (row.toMap()["path"] != doc->path)
                        continue;
                    book = row.toMap();
                    book["outline"] = doc->outline;
                    book["ratios"] = doc->ratios;
                    doc->serial = ++serial;
                    book["serial"] = serial;
                    book["display"] = settings.value(displayKey(doc->path)).toMap();
                    current = doc;
                    provider->setDocument(doc);
                    settings.setValue("last", doc->path);
                    break;
                }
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
    QSqlQuery q(db);
    q.prepare("UPDATE books SET page=min(?,total-1),fraction=?,zoom=?,horizontal=? WHERE path=?");
    q.addBindValue(page);
    q.addBindValue(qBound(0., fraction, 1.));
    q.addBindValue(qBound(.5, zoom, 4.));
    q.addBindValue(qBound(0., horizontal, 1.));
    q.addBindValue(book["path"]);
    if (!q.exec())
        qWarning() << q.lastError();
}
void Reader::back() {
    error.clear();
    settings.remove("last");
    settings.sync();
    current.reset();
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
            QFile::remove(coverPath(root, path));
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
