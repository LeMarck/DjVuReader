#pragma once
#include "updates.h"
#include "updatefiles.h"
#include <QCryptographicHash>
#include <QFile>
#include <QLockFile>
#include <memory>
#include <QPointer>
#include <QTemporaryDir>
#include <QNetworkReply>

#include <QLocalServer>
#include <functional>

enum class LaunchResult { Failed, Started, TimedOut };
enum class RestartResult { Failed, Confirmed, Unconfirmed };
void awaitRestart(QLocalServer *server, LaunchResult result, int timeoutMs,
                  std::function<void(RestartResult)> resolve);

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
    int progress = 0;
    enum Phase { Downloading, Verifying, Installing, Restarting, Complete };
    Q_ENUM(Phase)
    Phase phase = Downloading;
signals:
    void verified();
    void changed();
    void finished(QString error);

private:
    void install();
    void readChunk();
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
