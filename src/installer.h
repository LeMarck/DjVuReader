#pragma once
#include "updates.h"
#include <QCryptographicHash>
#include <QFile>
#include <QLockFile>
#include <memory>
#include <QPointer>
#include <QTemporaryDir>
#include <QNetworkReply>

class Installer : public QObject {
    Q_OBJECT
public:
    explicit Installer(QObject *parent);
    static QString target(Release::Package package);
    void start(QNetworkAccessManager *manager, const Release &release);
    void cancel();
    void fetch(QNetworkAccessManager *manager, const Release &release);
    int progress = 0;
    bool installing = false;
signals:
    void verified();
    void changed();
    void finished(QString error);
private:
    void install();
    void readChunk();
    std::unique_ptr<QLockFile> lock;
    std::unique_ptr<QTemporaryDir> stage;
    QTemporaryDir directory;
    QFile file;
    QCryptographicHash hash{QCryptographicHash::Sha256};
    QPointer<QNetworkReply> reply;
    Release info;
    QString destination;
    bool cancelled = false;
    bool failed = false;
};
