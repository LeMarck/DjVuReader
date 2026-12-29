#include "installer.h"
#include <utility>
#include <QCoreApplication>
#include <QDir>
#include <QNetworkAccessManager>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <QLocalServer>
#include <QUuid>
#if defined(Q_OS_WIN)
#include <windows.h>
#elif defined(Q_OS_LINUX)
#include <sys/syscall.h>
#include <fcntl.h>
#include <unistd.h>
#elif defined(Q_OS_MACOS)
#include <stdio.h>
#endif

using Package = Release::Package;
Installer::Installer(QObject *parent) : QObject(parent) {
}

#ifndef Q_OS_WIN
#include <sys/stat.h>

// Remember the original inode at launch, not when the download finishes.
static bool originalFile(const QString &path) {
    struct stat current{};
    if (path.isEmpty() || lstat(QFile::encodeName(path).constData(), &current) != 0)
        return false;
    static const auto initial = current;
    return current.st_dev == initial.st_dev && current.st_ino == initial.st_ino;
}
#endif

#ifndef Q_OS_WIN
// Keep the old executable available for rollback until restart succeeds.
static bool exchange(const QString &a, const QString &b) {
    const auto left = QFile::encodeName(a), right = QFile::encodeName(b);
#if defined(Q_OS_MACOS)
    return renamex_np(left.constData(), right.constData(), RENAME_SWAP) == 0;
#elif defined(Q_OS_LINUX)
    return syscall(SYS_renameat2, AT_FDCWD, left.constData(), AT_FDCWD, right.constData(), RENAME_EXCHANGE) ==
           0;
#else
    return false;
#endif
}
#endif

QString Installer::target(Package package) {
    [[maybe_unused]] const QString exe = QCoreApplication::applicationFilePath();
    [[maybe_unused]] const QDir bin = QCoreApplication::applicationDirPath();
    switch (package) {
#if defined(Q_OS_MACOS)
    case Package::Mac: {
        const QFileInfo bundle(bin.absoluteFilePath("../.."));
        const QString path = bundle.canonicalFilePath();
        if (originalFile(path) && QFileInfo(path + "/Contents/Frameworks/QtCore.framework").isDir() &&
            path.endsWith(".app") && !path.contains("/AppTranslocation/") &&
            QFileInfo(QFileInfo(path).absolutePath()).isWritable() &&
            QFileInfo(path + "/Contents/Info.plist").isFile())
            return path;
        break;
    }
#elif defined(Q_OS_LINUX)
    case Package::AppImage: {
        const QFileInfo image(qEnvironmentVariable("APPIMAGE"));
        const QDir mount(qEnvironmentVariable("APPDIR"));
        QFile original(image.absoluteFilePath());
        if (originalFile(image.absoluteFilePath()) && image.isAbsolute() &&
            original.open(QIODevice::ReadOnly) && original.seek(8) &&
            original.read(3) == QByteArray("AI\2", 3) && !qEnvironmentVariableIsEmpty("APPDIR") &&
            image.isFile() && !image.isSymLink() && image.isExecutable() &&
            QFileInfo(image.absolutePath()).isWritable() &&
            QFileInfo(mount.filePath("usr/bin/djvureader")) == QFileInfo(exe))
            return image.absoluteFilePath();
        break;
    }
    case Package::Debian:
        if (QFileInfo("/usr/bin/pkexec").isExecutable() &&
            QFileInfo("/usr/lib/djvureader/install-deb").isExecutable())
            return exe;
        break;
#elif defined(Q_OS_WIN)
    case Package::Setup:
    case Package::Portable:
        if (QFileInfo(bin.filePath("ReaderUpdate.exe")).isFile() && QFileInfo(bin.path()).isWritable())
            return exe;
        break;
#endif
    default:
        break;
    }
    return {};
}

void Installer::start(QNetworkAccessManager *manager, const Release &release) {
    destination = target(release.packageType);
    if (destination.isEmpty()) {
        emit finished("Автоматическая установка недоступна.");
        return;
    }
    connect(this, &Installer::verified, this, &Installer::install);
    fetch(manager, release, QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
}

void Installer::fetch(QNetworkAccessManager *manager, const Release &release, const QString &folder) {
    if (folder.isEmpty() || !release.verifiable() || release.download.isEmpty()) {
        emit finished("Нет проверяемого пакета для этой версии.");
        return;
    }
    lock = std::make_unique<QLockFile>(folder + "/update.lock");
    lock->setStaleLockTime(0);
    if (!lock->tryLock()) {
        emit finished("Обновление уже выполняется или каталог недоступен.");
        return;
    }
    directory = UpdateFiles::create(folder);
    if (!directory) {
        emit finished("Не удалось создать каталог обновления.");
        return;
    }
    info = release;
    file.setFileName(directory->filePath("update." + QFileInfo(info.download.fileName()).suffix()));
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        emit finished("Не удалось создать временный файл.");
        return;
    }
    QNetworkRequest req(info.download);
    req.setRawHeader("User-Agent", "DjVuReader");
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::UserVerifiedRedirectPolicy);
    req.setMaximumRedirectsAllowed(4);
    req.setTransferTimeout(30000);
    reply = manager->get(req);
    reply->setReadBufferSize(512LL * 1024);
    connect(reply, &QNetworkReply::redirected, this, [this](const QUrl &to) {
        if (to.scheme() == "https" && to.userInfo().isEmpty() && to.port(443) == 443 &&
            (to.host() == "github.com" || to.host() == "release-assets.githubusercontent.com" ||
             to.host() == "objects.githubusercontent.com")) {
            reply->redirectAllowed();
        } else
            reply->abort();
    });
    connect(reply, &QNetworkReply::readyRead, this, &Installer::readChunk);
    connect(reply, &QNetworkReply::finished, this, [this] {
        reply->deleteLater();
        if (cancelled) {
            emit finished({});
            return;
        }
        if (failed || reply->error() != QNetworkReply::NoError ||
            reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200) {
            emit finished("Не удалось загрузить обновление. Проверьте сеть и свободное место.");
            return;
        }
        phase = Verifying;
        emit changed();
        // Let the download animation settle before switching to installation.
        QTimer::singleShot(240, this, [this] {
            if (!file.flush() || file.size() != info.size || hash.result() != info.digest) {
                emit finished("Размер или SHA-256 не совпадает. Установка отменена.");
                return;
            }
            file.close();
            phase = Installing;
            emit changed();
            emit verified();
        });
    });
}

void Installer::readChunk() {
    while (reply->bytesAvailable() > 0) {
        const auto data = reply->read(128LL * 1024);
        if (data.isEmpty() || file.pos() + data.size() > info.size || file.write(data) != data.size()) {
            failed = true;
            reply->abort();
            return;
        }
        hash.addData(data);
    }
    progress = int(file.pos() * 100 / info.size);
    emit changed();
}

void Installer::cancel() {
    if (reply && phase == Downloading) {
        cancelled = true;
        reply->abort();
    }
}

void awaitRestart(QLocalServer *server, LaunchResult result, int timeoutMs,
                  std::function<void(RestartResult)> resolve) {
    // libc++ owns the captured callable until Qt releases the last copy of the lambda.
    // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks)
    auto finish = [server, resolve = std::move(resolve)](RestartResult outcome) {
        if (!server->isListening())
            return;
        server->close();
        resolve(outcome);
    };
    // A first frame is stronger evidence than the launcher's exit status.
    if (server->hasPendingConnections())
        return finish(RestartResult::Confirmed);
    if (result == LaunchResult::Failed)
        return finish(RestartResult::Failed);
    QObject::connect(
        server, &QLocalServer::newConnection, server, [finish] { finish(RestartResult::Confirmed); },
        Qt::SingleShotConnection);
    QTimer::singleShot(timeoutMs, server, [finish] { finish(RestartResult::Unconfirmed); });
}

void Installer::install() {
    const QString failure =
        "Установка не завершена. Закройте другие копии приложения или установите пакет вручную.";
#ifdef Q_OS_WIN
    // Run outside the application directory so Windows can replace the loaded DLLs.
    const QString helper = directory->filePath("ReaderUpdate.exe");
    QStringList args{QString::number(QCoreApplication::applicationPid()),
                     info.packageType == Package::Setup ? "setup" : "zip",
                     QDir::toNativeSeparators(file.fileName()), QDir::toNativeSeparators(destination)};
    const auto id = QUuid::createUuid().toString(QUuid::Id128);
    const auto eventFor = [&id](const QString &prefix) {
        const auto name = (prefix + id).toStdWString();
        return std::shared_ptr<void>(CreateEventW(nullptr, TRUE, FALSE, name.c_str()), CloseHandle);
    };
    auto painted = eventFor("Local\\DjVuReaderProgress-");
    auto proceed = eventFor("Local\\DjVuReaderProceed-");
    auto stop = eventFor("Local\\DjVuReaderStop-");
    args << id;
    if (dark)
        args << "--dark";
    if (!painted || !proceed || !stop ||
        !QFile::copy(QCoreApplication::applicationDirPath() + "/ReaderUpdate.exe", helper) ||
        !QProcess::startDetached(helper, args, directory->path())) {
        emit finished(failure);
        return;
    }
    // A later, unrelated reader exit must never authorize a timed-out update.
    auto watch = new QFutureWatcher<bool>(this);
    connect(watch, &QFutureWatcher<bool>::finished, this, [this, watch, proceed, stop, failure] {
        if (!watch->result() || !SetEvent(proceed.get())) {
            SetEvent(stop.get());
            emit finished(failure);
            return;
        }
        directory->setAutoRemove(false);
        QCoreApplication::exit(0);
    });
    watch->setFuture(
        QtConcurrent::run([painted] { return WaitForSingleObject(painted.get(), 15000) == WAIT_OBJECT_0; }));
#else
    QString candidate;
    if (info.packageType != Package::Debian) {
        stage =
            std::make_unique<QTemporaryDir>(QFileInfo(destination).absolutePath() + "/.djvureader-XXXXXX");
        if (!stage->isValid()) {
            emit finished(failure);
            return;
        }
        candidate = stage->filePath(info.packageType == Package::Mac ? "Reader.app" : "Reader.AppImage");
    }
    auto process = new QProcess(this);
    auto env = QProcessEnvironment::systemEnvironment();
    if (info.packageType == Package::AppImage) {
        for (const auto &key : {"APPIMAGE", "APPDIR", "LD_LIBRARY_PATH", "QT_PLUGIN_PATH", "QML_IMPORT_PATH"})
            env.remove(key);
    }
    env.insert("PATH", "/usr/bin:/bin:/usr/sbin:/sbin");
    process->setProcessEnvironment(env);
    process->setWorkingDirectory(directory->path());
    // Stop waiting for the staging shell, never kill a privileged package manager.
    const int limitMs = info.packageType == Package::Debian ? 600000 : 180000;
    QTimer::singleShot(limitMs, process, [process] {
        if (process->state() != QProcess::NotRunning) {
            process->terminate();
            QTimer::singleShot(5000, process, [process] {
                if (process->state() != QProcess::NotRunning)
                    process->kill();
            });
        }
    });
    connect(process, &QProcess::errorOccurred, this, [this, failure](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            emit finished(failure);
    });
    connect(process, &QProcess::finished, this,
            [this, failure, env, candidate](int code, QProcess::ExitStatus status) {
                if (code != 0 || status != QProcess::NormalExit || target(info.packageType) != destination) {
                    emit finished(failure);
                    return;
                }
#ifdef Q_OS_LINUX
                if (info.packageType == Package::AppImage) {
                    struct stat attributes{};
                    if (stat(QFile::encodeName(destination).constData(), &attributes) ||
                        chmod(QFile::encodeName(candidate).constData(), attributes.st_mode & 0777)) {
                        emit finished(failure);
                        return;
                    }
                }
#endif
                auto ready = new QLocalServer(this);
                ready->setSocketOptions(QLocalServer::UserAccessOption);
                const auto id = QUuid::createUuid().toString(QUuid::Id128);
                if (!ready->listen("DjVuReaderReady-" + id)) {
                    emit finished(failure);
                    return;
                }
                if (!candidate.isEmpty() && !exchange(candidate, destination)) {
                    emit finished(failure);
                    return;
                }
                phase = Restarting;
                emit changed();
                // The new window may signal readiness before the launcher exits.
                auto launch = new QFutureWatcher<LaunchResult>(this);
                connect(launch, &QFutureWatcher<LaunchResult>::finished, this,
                        [this, launch, ready, candidate, failure] {
                            awaitRestart(
                                ready, launch->result(), 30000,
                                [this, candidate, failure](RestartResult outcome) {
                                    if (outcome == RestartResult::Failed) {
                                        if (!candidate.isEmpty() && !exchange(candidate, destination))
                                            stage->setAutoRemove(false);
                                        emit finished(failure);
                                    } else if (outcome == RestartResult::Unconfirmed) {
                                        if (stage)
                                            stage->setAutoRemove(false);
                                        emit finished(
                                            "Новое окно не подтвердило запуск. Проверьте установку вручную.");
                                    } else {
                                        phase = Complete;
                                        emit changed();
                                        QTimer::singleShot(250, this, [] { QCoreApplication::exit(0); });
                                    }
                                });
                        });
                launch->setFuture(QtConcurrent::run([env, id, path = destination, dir = QDir::homePath(),
                                                     mac = info.packageType == Package::Mac] {
                    QProcess restart;
                    restart.setProcessEnvironment(env);
                    restart.setWorkingDirectory(dir);
                    if (mac) {
                        restart.start("/usr/bin/open", {"-n", path, "--args", "--updated", id});
                        if (!restart.waitForFinished(10000)) {
                            if (restart.error() != QProcess::Timedout)
                                return LaunchResult::Failed;
                            restart.kill();
                            restart.waitForFinished(1000);
                            return LaunchResult::TimedOut;
                        }
                        return restart.exitStatus() == QProcess::NormalExit && restart.exitCode() == 0
                                   ? LaunchResult::Started
                                   : LaunchResult::Failed;
                    }
                    restart.setProgram(path);
                    restart.setArguments({"--updated", id});
                    return restart.startDetached() ? LaunchResult::Started : LaunchResult::Failed;
                }));
            });
    QFile script(":/installer/install.sh");
    if (!script.open(QIODevice::ReadOnly)) {
        emit finished(failure);
        return;
    }
    const QString kind = info.packageType == Package::Mac      ? "mac"
                         : info.packageType == Package::Debian ? "deb"
                                                               : "appimage";
    process->setStandardInputFile(QProcess::nullDevice());
    process->start("/bin/sh", {"-c", QString::fromUtf8(script.readAll()), "installer", kind, file.fileName(),
                               candidate, info.version, QString::fromLatin1(info.digest.toHex())});
#endif
}
