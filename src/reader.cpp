#include "reader.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QtConcurrent>
#include <QGuiApplication>
#include <QStyleHints>
#include <QNativeGestureEvent>
#include <utility>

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
    connect(pages, &Pages::layerMissing, this, &Reader::layerMissing);
    QDir().mkpath(root);
    // 0 and 1 retain explicit choices. The former sepia slot now follows the OS.
    db.setDatabaseName(root + "/books.sqlite");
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
QVariantList Reader::recent() const {
    QVariantList list;
    QSqlQuery q(db);
    if (q.exec("SELECT * FROM books ORDER BY stamp DESC")) {
        while (q.next()) {
            QVariantMap row;
            for (auto key : {"path", "title", "total", "page", "fraction", "zoom", "horizontal", "cover"})
                row[key] = q.value(key);
            row["url"] = QUrl::fromLocalFile(row["path"].toString());
            list.append(row);
        }
    }
    return list;
}
void Reader::resume() {
    auto path = settings.value("last").toString();
    if (!path.isEmpty())
        open(QUrl::fromLocalFile(path));
}
void Reader::open(const QUrl &url) {
    if (busy)
        return;
    busy = true;
    error.clear();
    emit changed();
    auto watcher = new QFutureWatcher<std::shared_ptr<Document>>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher] {
        auto doc = watcher->result();
        watcher->deleteLater();
        busy = false;
        if (book.isEmpty())
            settings.remove("last");
        error = doc->error;
        if (error.isEmpty()) {
            auto cover = root + "/" +
                         QCryptographicHash::hash(doc->path.toUtf8(), QCryptographicHash::Sha256).toHex() +
                         ".png";
            doc->cover.save(cover);
            QSqlQuery q(db);
            q.prepare("INSERT INTO books(path,title,total,stamp,cover) VALUES(?,?,?,?,?) "
                      "ON CONFLICT(path) DO UPDATE SET stamp=excluded.stamp,total=excluded.total,"
                      "title=excluded.title,cover=excluded.cover,page=min(page,excluded.total-1)");
            q.addBindValue(doc->path);
            q.addBindValue(doc->title);
            q.addBindValue(doc->ratios.size());
            q.addBindValue(QDateTime::currentMSecsSinceEpoch());
            q.addBindValue(QUrl::fromLocalFile(cover).toString());
            if (!q.exec())
                error = q.lastError().text();
            else {
                if (!book.isEmpty())
                    emit replacingBook();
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
    QSqlQuery q(db);
    q.prepare("DELETE FROM books WHERE path=? RETURNING cover");
    q.addBindValue(path);
    if (q.exec() && q.next()) {
        settings.remove(displayKey(path));
        QFile::remove(QUrl(q.value(0).toString()).toLocalFile());
        q.finish();
    }
    emit changed();
}
