#include "updates.h"
#include "installer.h"
#include "release_reply.h"
#include <QtTest>
#include <QLocalSocket>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

class UpdateTests : public QObject {
    Q_OBJECT
    using Package = Release::Package;
    static QByteArray response(const QString &name = {}, const QString &host = "github.com") {
        const QString url = "https://" + host + "/LeMarck/DjVuReader/releases/download/v1.10.0/" + name;
        return QJsonDocument(QJsonObject{{"tag_name", "v1.10.0"},
                                         {"draft", false},
                                         {"prerelease", false},
                                         {"body", "- Изменения\r\n\r\n## Скачать\r\nlinks"},
                                         {"assets", QJsonArray{QJsonObject{
                                                        {"name", name},
                                                        {"state", "uploaded"},
                                                        {"digest", "sha256:" + QString(64, QChar(97))},
                                                        {"size", 512},
                                                        {"browser_download_url", url}}}}})
            .toJson(QJsonDocument::Compact);
    }
private slots:
    void restart() {
        for (auto result : {LaunchResult::Failed, LaunchResult::Started, LaunchResult::TimedOut}) {
            for (bool signal : {false, true}) {
                QLocalServer server;
                QVERIFY(server.listen(QUuid::createUuid().toString(QUuid::Id128)));
                QLocalSocket client;
                if (signal && result != LaunchResult::Started) {
                    client.connectToServer(server.serverName());
                    QTRY_VERIFY(server.hasPendingConnections());
                }
                QList<RestartResult> outcomes;
                constexpr int confirmationTimeoutMs = 3000;
                awaitRestart(&server, result, signal ? confirmationTimeoutMs : 10,
                             [&](RestartResult r) { outcomes.append(r); });
                if (signal && result == LaunchResult::Started)
                    client.connectToServer(server.serverName());
                QTRY_COMPARE(outcomes.size(), 1);
                QCOMPARE(outcomes.first(), signal                           ? RestartResult::Confirmed
                                           : result == LaunchResult::Failed ? RestartResult::Failed
                                                                            : RestartResult::Unconfirmed);
                QVERIFY(!server.isListening());
                if (signal && result == LaunchResult::Started) {
                    // Keep the server alive while the pending timeout fires after confirmation.
                    QTest::qWait(confirmationTimeoutMs + 200);
                    QCOMPARE(outcomes.size(), 1);
                }
            }
        }
    }
    void versions() {
        const auto data = response();
        const auto newer = Release::parse(data, "1.9.9", Package::Other);
        QCOMPARE(newer.version, "1.10.0");
        QCOMPARE(newer.notes, "- Изменения");
        QVERIFY(newer.download.isEmpty());
        for (const auto &installed : {"1.10.0", "2.0.0"}) {
            auto r = Release::parse(data, installed, Package::Other);
            QVERIFY(r.version.isEmpty() && r.error.isEmpty());
        }
        for (const auto &bad : {QByteArray("{}"), QByteArray("invalid"),
                                response().replace("\"draft\":false", "\"draft\":true"),
                                response().replace("\"prerelease\":false", "\"prerelease\":true"),
                                response().replace("v1.10.0", "v1.10.0-beta"),
                                response().replace("v1.10.0", "v1.10.0/other")}) {
            auto r = Release::parse(bad, "1.0.0", Package::Other);
            QVERIFY(!r.error.isEmpty() && r.download.isEmpty());
        }
    }
    void localizedNotes() {
        QTemporaryDir dir;
        ReleaseNetwork net;
        Updates u(dir.path(), &net);
        auto check = [&](const QString &body, const QString &fallback, const QString &english) {
            auto json = QJsonDocument::fromJson(response()).object();
            json["body"] = body;
            net.body = QJsonDocument(json).toJson();
            u.check();
            QTRY_VERIFY(!u.busy());
            QCOMPARE(u.notes(), fallback);
            QCOMPARE(u.englishNotes(), english);
        };
        check("Русский\r\n## Скачать\r\nlinks\r\n## What's new\r\nEnglish\n## Other\nlinks", "Русский",
              "English");
        check("Русский\n## Скачать\nlinks", "Русский", "");
        check("## Скачать\nlinks\n## What's new\nEnglish", "English", "English");
        check("## Скачать\nlinks\n## What's new\n", "", "");
    }
    void history() {
        QTemporaryDir dir;
        ReleaseNetwork net;
        QCoreApplication::setApplicationVersion("1.9.8");
        net.body = response();
        const QByteArray ru = "## 1.10.0 — Новое\n- Новости\n## 1.9.9 — Исправления\n- Исправлено";
        const QByteArray en = "## 1.10.0 — New\n- News\n## 1.9.9 — Fixes\n- Fixed";
        net.russianHistory = ru + "\n## 1.9.8 — Старое\n- Не показывать";
        net.englishHistory = en + "\n## 1.9.8 — Installed\n- Hidden";
        Updates u(dir.path(), &net);
        QSignalSpy offered(&u, &Updates::available);
        u.check();
        QTRY_COMPARE(u.notes(), QString::fromUtf8(ru));
        QTRY_COMPARE(u.englishNotes(), QString::fromUtf8(en));
        QCOMPARE(offered.count(), 1);
        QCOMPARE(net.historyRequests.size(), 2);
        QCOMPARE(net.historyRequests.first(),
                 QUrl("https://raw.githubusercontent.com/LeMarck/DjVuReader/v1.10.0/CHANGELOG.md"));
        QCOMPARE(net.historyRequests.last().fileName(), "CHANGELOG.en.md");
        const auto complete = net.russianHistory;
        for (const auto &bad : {QByteArray(), QByteArray(512 * 1024 + 1, 'a'), ru,
                                QByteArray(complete).replace("1.9.8", "1.9.7"),
                                QByteArray(complete).replace("1.10.0", "1.11.0"),
                                QByteArray(complete).replace("1.9.9", "1.10.0"),
                                QByteArray(complete).replace("1.9.9", "1.9.9-beta")}) {
            net.russianHistory = bad;
            u.check();
            QTRY_VERIFY(!u.busy());
            QTRY_COMPARE(u.englishNotes(), QString::fromUtf8(en));
            QVERIFY(u.error().isEmpty());
            QCOMPARE(u.notes(), "- Изменения");
        }
        net.historyRequests.clear();
        net.body = response().replace("1.10.0", "1.9.9");
        u.check();
        QTRY_VERIFY(!u.busy());
        QCOMPARE(u.notes(), "- Изменения");
        QVERIFY(net.historyRequests.isEmpty());
    }
    void assets() {
        const QMap<Package, QString> expected{{Package::Setup, "DjVuReader-1.10.0-Windows-x64-Setup.exe"},
                                              {Package::Portable, "DjVuReader-1.10.0-Windows-x64.zip"},
                                              {Package::Mac, "DjVuReader-1.10.0-macOS-arm64.dmg"},
                                              {Package::AppImage, "DjVuReader-1.10.0-x86_64.AppImage"},
                                              {Package::Debian, "djvureader_1.10.0-1_amd64.deb"}};
        for (auto it = expected.begin(); it != expected.end(); ++it) {
            auto parse = [&](const QByteArray &data) { return Release::parse(data, "1.1.3", it.key()); };
            QCOMPARE(parse(response(it.value())).download.fileName(), it.value());
            QVERIFY(parse(response(it.value())).verifiable());
            QVERIFY(!parse(response(it.value()).replace("sha256:", "md5:")).verifiable());
            QVERIFY(!parse(response(it.value()).replace("512", "0")).verifiable());
            QVERIFY(parse(response(it.value(), "example.org")).download.isEmpty());
            QVERIFY(parse(response(it.value()).replace("uploaded", "new")).download.isEmpty());
            QVERIFY(parse(response("wrong.zip")).download.isEmpty());
        }
    }
    void manifest() {
        const auto name = QStringLiteral("DjVuReader-1.10.0-Windows-x64.zip");
        auto json = QJsonDocument::fromJson(response(name)).object();
        auto assets = json["assets"].toArray();
        const auto second = QJsonObject{{"name", "A.png"}, {"digest", "sha256:" + QString(64, 'b')}};
        assets.append(second);
        assets.append(QJsonObject{{"name", "SHA256SUMS.txt"}});
        auto parse = [&] {
            json["assets"] = assets;
            return Release::parse(QJsonDocument(json).toJson(), "1.1.3", Package::Portable);
        };
        const auto sums =
            QByteArray(64, 'b') + "  A.png\n" + QByteArray(64, 'a') + "  " + name.toLatin1() + "\n";
        QCOMPARE(parse().manifestDigest, QCryptographicHash::hash(sums, QCryptographicHash::Sha256));
        assets.append(second);
        QVERIFY(parse().manifestDigest.isEmpty());
        QVERIFY(!parse().verifiable());
    }
    void verifyDownload_data() {
        QTest::addColumn<QByteArray>("bytes");
        QTest::addColumn<QString>("fault");
        QTest::addColumn<bool>("cancel");
        QTest::addColumn<bool>("valid");
        QTest::newRow("valid") << QByteArray("reader") << QString() << false << true;
        QTest::newRow("truncated") << QByteArray("read") << QString() << false << false;
        QTest::newRow("oversized") << QByteArray("reader!") << QString() << false << false;
        QTest::newRow("corrupt") << QByteArray("Reader") << QString() << false << false;
        QTest::newRow("cancel") << QByteArray("reader") << QString() << true << false;
        for (auto fault : {"tag", "workflow", "manifest", "conclusion", "missing"})
            QTest::newRow(fault) << QByteArray("reader") << QString::fromLatin1(fault) << false << false;
    }
    void verifyDownload() {
        QFETCH(QString, fault);
        QFETCH(QByteArray, bytes);
        QFETCH(bool, cancel);
        QFETCH(bool, valid);
        ReleaseNetwork net;
        net.body = bytes;
        Release info;
        info.download = QUrl("https://github.com/LeMarck/DjVuReader/releases/download/v1.1.3/test.zip");
        info.version = "1.1.3";
        info.manifestDigest = QByteArray(32, 'x');
        const QString root = "/repos/LeMarck/DjVuReader/";
        const QString sha(40, 'a');
        net.origin[root + "commits/refs/tags/v1.1.3"] = QByteArray(40, fault == "tag" ? 'c' : 'a');
        const QJsonObject run{{"path", fault == "workflow" ? "other.yml" : ".github/workflows/release.yml"},
                              {"head_branch", "v1.1.3"},
                              {"event", "push"},
                              {"head_sha", sha},
                              {"id", 42},
                              {"conclusion", "success"}};
        net.origin[root + "actions/workflows/release.yml/runs"] =
            QJsonDocument(QJsonObject{{"workflow_runs", QJsonArray{run}}}).toJson();
        const QJsonObject receipt{
            {"name", "verified v1.1.3 " +
                         QString::fromLatin1(QByteArray(32, fault == "manifest" ? 'y' : 'x').toHex())},
            {"head_sha", sha},
            {"run_id", 42},
            {"conclusion", fault == "conclusion" ? "failure" : "success"}};
        if (fault != "missing")
            net.origin[root + "actions/runs/42/jobs"] =
                QJsonDocument(QJsonObject{{"jobs", QJsonArray{receipt}}}).toJson();
        info.size = 6;
        info.digest = QCryptographicHash::hash("reader", QCryptographicHash::Sha256);
        QTemporaryDir profile;
        auto task = std::make_unique<Installer>(nullptr);
        auto &job = *task;
        QList<Installer::Phase> phases;
        connect(&job, &Installer::changed, this, [&] { phases.append(job.phase); });
        QSignalSpy verified(&job, &Installer::verified);
        QSignalSpy done(&job, &Installer::finished);
        job.fetch(&net, info, profile.path());
        QDir cache(profile.filePath("update-cache"));
        QCOMPARE(cache.entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 1);
        QVERIFY(!UpdateFiles::clean(profile.path()));
        if (cancel)
            job.cancel();
        QTRY_COMPARE(verified.count() + done.count(), 1);
        QCOMPARE(verified.count(), valid ? 1 : 0);
        QCOMPARE(phases.contains(Installer::Installing), valid);
        if (valid) {
            QCOMPARE(job.progress, 100);
            QCOMPARE(phases, QList<Installer::Phase>(
                                 {Installer::Downloading, Installer::Verifying, Installer::Installing}));
        } else
            QCOMPARE(done.first().first().toString().isEmpty(), cancel);
        task.reset();
        QVERIFY(cache.isEmpty());
    }
#ifdef Q_OS_MACOS
    void interruptedMount() {
        QTemporaryDir profile;
        auto job = UpdateFiles::create(profile.path());
        QVERIFY(job);
        job->setAutoRemove(false);
        const auto mount = job->filePath("update.dmg.volume");
        const auto payload = job->filePath("update.dmg");
        QVERIFY(QFile(payload).open(QIODevice::WriteOnly));
        QVERIFY(QDir().mkdir(mount));
        QVERIFY(QFile(mount + "/keep").open(QIODevice::WriteOnly));
        QVERIFY(!UpdateFiles::clean(profile.path()));
        QVERIFY(QFile::exists(payload));
        QVERIFY(QFile::remove(mount + "/keep"));
        QVERIFY(UpdateFiles::clean(profile.path()));
        QVERIFY(!QFile::exists(job->path()));
    }
#endif
    void interruptedUpdate() {
        QTemporaryDir profile;
        auto create = [&] { return UpdateFiles::create(profile.path()); };
        auto job = create(), recovery = create(), foreign = create(), unmarked = create();
        QVERIFY(job && recovery && foreign && unmarked);
        for (auto dir : {job.get(), recovery.get(), foreign.get(), unmarked.get()}) {
            dir->setAutoRemove(false);
            QVERIFY(QFile(dir->filePath("update.zip")).open(QIODevice::NewOnly | QIODevice::WriteOnly));
        }
        QVERIFY(QDir().mkdir(recovery->filePath("backup")));
        QVERIFY(QFile(foreign->filePath("notes")).open(QIODevice::WriteOnly));
        QVERIFY(QFile::remove(unmarked->filePath(".owner")));
        const auto helper = job->filePath("ReaderUpdate.exe");
        QVERIFY(QFile(helper).open(QIODevice::WriteOnly));
        QLockFile lock(profile.filePath("update.lock"));
        QVERIFY(lock.tryLock());
        QVERIFY(!UpdateFiles::clean(profile.path()));
        QVERIFY(QFile::exists(helper));
        lock.unlock();
#ifdef Q_OS_WIN
        HANDLE mutex = CreateMutexW(nullptr, FALSE, L"Local\\OpenReader.DjVuReader.Update");
        QVERIFY(mutex);
        const bool cleanedWhileRunning = UpdateFiles::clean(profile.path());
        CloseHandle(mutex);
        QVERIFY(!cleanedWhileRunning);
        QVERIFY(QFile::exists(helper));
        HANDLE busy =
            CreateFileW(helper.toStdWString().c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        QVERIFY(busy != INVALID_HANDLE_VALUE);
        const bool done = UpdateFiles::clean(profile.path());
        CloseHandle(busy);
        QVERIFY(!done);
        QVERIFY(QFile::exists(helper));
#else
        auto linked = create();
        QVERIFY(linked);
        const auto book = profile.filePath("book.djvu");
        QVERIFY(QFile(book).open(QIODevice::WriteOnly));
        QVERIFY(QFile::link(book, linked->filePath("update.zip")));
        QVERIFY(UpdateFiles::clean(profile.path()));
        QVERIFY(QFile::exists(book) && QFile::exists(linked->filePath("update.zip")));
#endif
        QVERIFY(UpdateFiles::clean(profile.path()));
        QVERIFY(!QFile::exists(job->path()));
        QVERIFY(UpdateFiles::clean(profile.path()));
        QVERIFY(QFile::exists(recovery->filePath("backup")));
        QVERIFY(QFile::exists(foreign->filePath("notes")));
        QVERIFY(QFile::exists(unmarked->filePath("update.zip")));
    }
    void everyStartup() {
        QTemporaryDir dir;
        QSettings prefs(dir.filePath("session.ini"), QSettings::IniFormat);
        prefs.setValue("updates/lastAttempt", QDateTime::currentSecsSinceEpoch());
        QCoreApplication::setApplicationVersion("1.1.4");
        ReleaseNetwork net;
        net.body = response();
        // Reopen the same profile immediately after an offline launch and
        // again after dismissing the offer without installing.
        for (int launch = 1; launch <= 3; ++launch) {
            net.status = launch == 1 ? 0 : 200;
            Updates u(dir.path(), &net);
            QSignalSpy offered(&u, &Updates::available);
            u.startup();
            QTRY_VERIFY(!u.busy());
            QCOMPARE(net.requests, launch);
            QCOMPARE(offered.count(), launch == 1 ? 0 : 1);
            QVERIFY(!u.transferring());
            QVERIFY(!prefs.contains("updates/lastAttempt"));
        }
    }
    void previousPreference() {
        for (bool enabled : {false, true}) {
            QTemporaryDir dir;
            QSettings prefs(dir.filePath("session.ini"), QSettings::IniFormat);
            prefs.setValue("updates/automatic", enabled);
            ReleaseNetwork net;
            Updates u(dir.path(), &net);
            u.startup();
            QTRY_VERIFY(!u.busy());
            QCOMPARE(net.requests, 1);
            QVERIFY(!prefs.contains("updates/automatic"));
        }
    }
    void requests() {
        QTemporaryDir dir;
        ReleaseNetwork net;
        net.body = response();
        QCoreApplication::setApplicationVersion("1.1.3");
        Updates u(dir.path(), &net);
        QSignalSpy offered(&u, &Updates::available);
        u.startup();
        u.check();
        QVERIFY(u.busy());
        QCOMPARE(net.requests, 1);
        QCOMPARE(net.url, QUrl("https://api.github.com/repos/LeMarck/DjVuReader/releases/latest"));
        QTRY_VERIFY(!u.busy());
        QCOMPARE(offered.count(), 1);
        QCOMPARE(u.version(), "1.10.0");
        for (int code : {0, 302, 403, 429, 500}) {
            net.status = code;
            u.check();
            QTRY_VERIFY(!u.busy());
            QVERIFY(!u.error().isEmpty());
            QCOMPARE(u.version(), "1.10.0");
            QCOMPARE(u.notes(), "- Изменения");
            QCOMPARE(offered.count(), 1);
        }
        net.status = 200;
        net.body.replace("1.10.0", "1.1.2");
        u.check();
        QTRY_VERIFY(!u.busy());
        QVERIFY(u.error().isEmpty() && u.version().isEmpty());
    }
};
QTEST_GUILESS_MAIN(UpdateTests)
#include "updates.moc"
