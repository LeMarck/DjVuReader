#pragma once
#include "updates.h"
#include "updatefiles.h"
#include <QCryptographicHash>
#include <QFile>
#include <QFutureWatcher>
#include <QLockFile>
#include <memory>
#include <QPointer>
#include <QTemporaryDir>
#include <QNetworkReply>

#include <QLocalServer>
#include <QTimer>
#include <functional>
#include <utility>

enum class LaunchResult { Failed, Started, TimedOut };
enum class RestartResult { Failed, Confirmed, Unconfirmed };
template <typename Callback>
void awaitRestart(QLocalServer *server, LaunchResult result, int timeoutMs, Callback resolve,
                  const std::function<bool()> &exited = {}) {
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
    const auto probe = [server, finish, exited](bool deadline) {
        if (!server->isListening())
            return;
        const bool stopped = exited && exited();
        if (!stopped && !deadline)
            return;
        // A first frame notification can still be queued in the kernel.
        if (server->hasPendingConnections() || server->waitForNewConnection(0))
            return finish(RestartResult::Confirmed);
        finish(stopped ? RestartResult::Failed : RestartResult::Unconfirmed);
    };
    if (exited) {
        auto check = new QTimer(server);
        QObject::connect(check, &QTimer::timeout, server, [server, check, probe] {
            if (server->isListening())
                probe(false);
            else
                check->stop();
        });
        check->start(100);
    }
    QTimer::singleShot(timeoutMs, server, [probe] { probe(true); });
}

#ifndef Q_OS_WIN
// An empty callback means the swap failed. A rollback must only touch the swapped pair.
std::function<bool()> swapUpdate(const QString &candidate, const QString &destination);
bool updateProcessExited(qint64 pid);
#endif

class Installer : public QObject {
    Q_OBJECT
public:
    explicit Installer(QObject *parent);
    static QString target(Release::Package package);
    void start(QNetworkAccessManager *manager, const Release &release);
    void cancel();
    bool wasCancelled() const { return cancelled; }
    void fetch(QNetworkAccessManager *manager, const Release &release, const QString &folder);
    bool dark = false;
    bool english = false;
    int progress = 0;
    enum Phase { Downloading, Verifying, Installing, Restarting, Complete, Unconfirmed };
    Q_ENUM(Phase)
    Phase phase = Downloading;
signals:
    void verified();
    void changed();
    void finished(QString error);

private:
    void install();
    void readChunk();
#ifndef Q_OS_WIN
    QFutureWatcher<qint64> launch;
#endif
    std::unique_ptr<QLockFile> lock;
    std::unique_ptr<QTemporaryDir> stage;
    UpdateFiles::Job directory;
    QFile file;
    QCryptographicHash hash{QCryptographicHash::Sha256};
    QPointer<QNetworkReply> reply;
    Release info;
    QString destination;
    bool cancelled = false;
    bool failed = false;
};
