#include "provenance.h"
#include "updates.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>

namespace {
class OriginCheck final : public QObject {
public:
    OriginCheck(QObject *owner, QNetworkAccessManager *network, const Release &release,
                std::function<void(bool)> done)
        : QObject(owner), manager(network), tag("v" + release.version),
          expected("verified " + tag + " " + QString::fromLatin1(release.manifestDigest.toHex())),
          resolve(std::move(done)) {}

    void start() { request("commits/refs/tags/" + tag, true); }

private:
    void finish(bool ok) {
        deleteLater();
        resolve(ok);
    }
    void request(const QString &path, bool shaOnly = false) {
        QNetworkRequest req(QUrl("https://api.github.com/repos/LeMarck/DjVuReader/" + path));
        req.setRawHeader("User-Agent", "DjVuReader");
        req.setRawHeader("Accept", shaOnly ? "application/vnd.github.sha" : "application/vnd.github+json");
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        auto *reply = manager->get(req);
        constexpr qint64 limit = 512LL * 1024;
        reply->setReadBufferSize(limit + 1);
        connect(reply, &QNetworkReply::readyRead, reply, [reply] {
            if (reply->bytesAvailable() > limit)
                reply->abort();
        });
        QTimer::singleShot(15000, reply, [reply] {
            if (reply->isRunning())
                reply->abort();
        });
        connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
        connect(reply, &QNetworkReply::finished, this, [this, reply, shaOnly] {
            if (reply->error() != QNetworkReply::NoError ||
                reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200 ||
                reply->bytesAvailable() > limit)
                return finish(false);
            auto data = reply->readAll();
            if (shaOnly) {
                auto sha = data.trimmed();
                if (sha.size() != 40 || QByteArray::fromHex(sha).toHex() != sha)
                    return finish(false);
                commit = QString::fromLatin1(sha);
                request("actions/workflows/release.yml/runs?event=push&branch=" + tag +
                        "&status=success&per_page=5");
                return;
            }
            const auto body = QJsonDocument::fromJson(data).object();
            if (!runId) {
                for (const auto &value : body["workflow_runs"].toArray()) {
                    const auto run = value.toObject();
                    if (run["path"] != ".github/workflows/release.yml" || run["head_branch"] != tag ||
                        run["event"] != "push" || run["head_sha"] != commit ||
                        run["conclusion"] != "success" || run["id"].toInteger() <= 0)
                        continue;
                    runId = run["id"].toInteger();
                    request("actions/runs/" + QString::number(runId) + "/jobs?per_page=100");
                    return;
                }
            } else {
                for (const auto &value : body["jobs"].toArray()) {
                    const auto job = value.toObject();
                    if (job["run_id"].toInteger() == runId && job["head_sha"] == commit &&
                        job["name"] == expected && job["conclusion"] == "success")
                        return finish(true);
                }
            }
            finish(false);
        });
    }
    QNetworkAccessManager *manager;
    QString tag, expected, commit;
    qint64 runId = 0;
    std::function<void(bool)> resolve;
};
} // namespace

void verifyOrigin(QObject *owner, QNetworkAccessManager *network, const Release &release,
                  std::function<void(bool)> done) {
    if (release.manifestDigest.size() != 32 || release.version.isEmpty())
        return done(false);
    auto *check = new OriginCheck(owner, network, release, std::move(done));
    check->start();
}
