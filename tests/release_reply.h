#pragma once
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <cstring>

// Deliver responses through the event loop, with no external requests.
class ReleaseReply final : public QNetworkReply {
public:
    ReleaseReply(QObject *parent, int status, QByteArray body)
        : QNetworkReply(parent), payload(std::move(body)) {
        setAttribute(QNetworkRequest::HttpStatusCodeAttribute, status);
        open(QIODevice::ReadOnly);
        QTimer::singleShot(0, this, [this, status] {
            if (!status)
                setError(HostNotFoundError, "offline");
            if (!payload.isEmpty())
                emit readyRead();
            setFinished(true);
            emit finished();
        });
    }
    qint64 bytesAvailable() const override { return payload.size() + QNetworkReply::bytesAvailable(); }
    void abort() override { setError(OperationCanceledError, "aborted"); }
    qint64 readData(char *data, qint64 size) override {
        if (payload.isEmpty())
            return -1;
        const auto n = qMin<qint64>(size, payload.size());
        std::memcpy(data, payload.constData(), n);
        payload.remove(0, n);
        return n;
    }

private:
    QByteArray payload;
};

class ReleaseNetwork final : public QNetworkAccessManager {
public:
    int requests = 0;
    int status = 200;
    QByteArray body;
    QUrl url;
    QNetworkReply *createRequest(Operation, const QNetworkRequest &request, QIODevice *) override {
        ++requests;
        url = request.url();
        return new ReleaseReply(this, status, body);
    }
};
