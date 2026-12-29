#include "updatefiles.h"
#include <QDir>
#include <QFile>
#include <QLockFile>
#include <QRegularExpression>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {
bool linked(const QFileInfo &entry) {
    return entry.isSymLink() || entry.isJunction();
}

QByteArray signature(const QDir &job) {
    return "DjVuReader/update-v1\n" + job.dirName().toUtf8() + "\n";
}

bool cleanJob(const QDir &job) {
    const QString owner = job.filePath(".owner");
    QFile marker(owner);
    if (linked(QFileInfo(owner)) || !QFileInfo(owner).isFile() || !marker.open(QIODevice::ReadOnly) ||
        marker.read(128) != signature(job))
        return true;
    marker.close();

    // Never descend into unpacked trees, mounted images or recovery backups.
    const QStringList names = {"ReaderUpdate.exe", "update.zip",      "update.exe",
                               "update.deb",       "update.AppImage", "update.dmg"};
    const auto entries =
        job.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
    QStringList files;
    bool mountPoint = false;
    for (const auto &entry : entries) {
        if (linked(entry))
            return true;
#ifdef Q_OS_MACOS
        if (entry.isDir() && entry.fileName() == "update.dmg.volume") {
            mountPoint = true;
            continue;
        }
#endif
        if (!entry.isFile())
            return true;
        if (entry.fileName() == ".owner")
            continue;
        if (!names.contains(entry.fileName()))
            return true;
        files.append(entry.fileName());
    }
    // rmdir succeeds only for an empty, unmounted directory.
    if (mountPoint && !job.rmdir("update.dmg.volume"))
        return false;
    for (const auto &name : names)
        if (files.contains(name) && !QFile::remove(job.filePath(name)))
            return false;
    return marker.remove() && QDir().rmdir(job.path());
}
} // namespace

void UpdateFiles::Cleanup::operator()(QTemporaryDir *job) const {
    const QDir path(job->path());
    const bool cleanup = job->autoRemove();
    job->setAutoRemove(false);
    delete job;
    if (cleanup && !linked(QFileInfo(path.path())))
        cleanJob(path);
}

UpdateFiles::Job UpdateFiles::create(const QString &folder) {
    const auto root = folder + "/update-cache";
    if (folder.isEmpty() || linked(QFileInfo(root)) || !QDir().mkpath(root))
        return {};
    auto job = std::make_unique<QTemporaryDir>(root + "/job-XXXXXX");
    if (!job->isValid())
        return {};
    QFile marker(job->filePath(".owner"));
    const auto data = signature(QDir(job->path()));
    if (!marker.open(QIODevice::WriteOnly | QIODevice::NewOnly) || marker.write(data) != data.size() ||
        !marker.flush())
        return {};
    return Job(job.release());
}

bool UpdateFiles::clean(const QString &folder) {
    QDir root(folder + "/update-cache");
    if (folder.isEmpty() || !root.exists() || linked(QFileInfo(root.path())))
        return true;
    QLockFile lock(folder + "/update.lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock())
        return false;
#ifdef Q_OS_WIN
    // The helper outlives the process holding update.lock.
    if (auto handle = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\OpenReader.DjVuReader.Update")) {
        CloseHandle(handle);
        return false;
    }
    if (GetLastError() != ERROR_FILE_NOT_FOUND)
        return false;
#endif
    static const QRegularExpression jobName("^job-[a-zA-Z0-9]{6}$");
    bool done = true;
    for (const auto &entry : root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (!linked(entry) && jobName.match(entry.fileName()).hasMatch() && !cleanJob(QDir(entry.filePath())))
            done = false;
    }
    return done;
}
