#pragma once

#include <QDateTime>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QTimer>
#include <functional>

// Watch the directory as well: editors often replace the original by renaming a temporary file.
class DocumentWatch {
public:
    struct Revision {
        qint64 size = 0;
        QDateTime modified, created, metadataChanged;

        static Revision read(const QFileInfo &info) {
            return {info.size(), info.lastModified(), info.birthTime(), info.metadataChangeTime()};
        }
        bool operator==(const Revision &) const = default;
    };

    DocumentWatch() {
        settle.setSingleShot(true);
        settle.setInterval(400);
        QObject::connect(&watcher, &QFileSystemWatcher::fileChanged, &settle, [this](const QString &file) {
            if (file == path)
                settle.start();
        });
        QObject::connect(&watcher, &QFileSystemWatcher::directoryChanged, &settle, [this] {
            if (!settle.isActive())
                settle.start();
        });
        QObject::connect(&settle, &QTimer::timeout, &settle, [this] {
            if (path.isEmpty())
                return;
            QFileInfo info(path);
            if (!info.isFile() || !info.isReadable()) {
                notified = true;
                return;
            }
            const bool attached = watcher.files().contains(path);
            const bool replaced = trackingFile && !attached;
            trackingFile = attached || watcher.addPath(path);
            const auto current = Revision::read(info);
            // Some backends report a delayed file event after the directory
            // event for the same atomic replacement. Notify once per revision.
            const bool changed = replaced || notified || revision != current;
            revision = current;
            notified = false;
            if (changed && onChange)
                onChange();
        });
    }

    void watch(const QString &file) {
        watch(file, file.isEmpty() ? Revision{} : Revision::read(QFileInfo(file)));
    }

    void watch(const QString &file, const Revision &opened) {
        settle.stop();
        auto paths = watcher.files() + watcher.directories();
        if (!paths.isEmpty())
            watcher.removePaths(paths);
        path = file;
        if (path.isEmpty())
            return;
        QFileInfo info(path);
        revision = opened;
        notified = false;
        watcher.addPath(info.absolutePath());
        trackingFile = watcher.addPath(path);
        // The path can already refer to another file by the time decoding finishes.
        if (!trackingFile || revision != Revision::read(info))
            settle.start();
    }

    std::function<void()> onChange;

private:
    QFileSystemWatcher watcher;
    QTimer settle;
    QString path;
    Revision revision;
    bool notified = false;
    bool trackingFile = false;
};
