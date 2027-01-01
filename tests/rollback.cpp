#include "installer.h"
#include <QLocalSocket>
#include <QProcess>
#include <QtTest>

class RollbackTests : public QObject {
    Q_OBJECT
private slots:
    void earlyExit() {
        QLocalServer server;
        QVERIFY(server.listen(QUuid::createUuid().toString(QUuid::Id128)));
        QList<RestartResult> outcomes;
        awaitRestart(
            &server, LaunchResult::Started, 5000, [&](RestartResult result) { outcomes.append(result); },
            [] { return true; });
        QTRY_COMPARE_WITH_TIMEOUT(outcomes.size(), 1, 2000);
        QCOMPARE(outcomes.first(), RestartResult::Failed);
    }

    void lateOrConfirmed_data() {
        QTest::addColumn<bool>("confirmed");
        QTest::newRow("late") << false;
        QTest::newRow("confirmed") << true;
    }

    void lateOrConfirmed() {
        QFETCH(bool, confirmed);
        QLocalServer server;
        QVERIFY(server.listen(QUuid::createUuid().toString(QUuid::Id128)));
        QLocalSocket client;
        QList<RestartResult> outcomes;
        bool stopped = false;
        awaitRestart(
            &server, LaunchResult::Started, confirmed ? 2000 : 20,
            [&](RestartResult result) { outcomes.append(result); }, [&] { return stopped; });
        if (confirmed)
            client.connectToServer(server.serverName());
        QTRY_COMPARE(outcomes.size(), 1);
        stopped = true;
        QTest::qWait(150);
        QCOMPARE(outcomes.size(), 1);
        QCOMPARE(outcomes.first(), confirmed ? RestartResult::Confirmed : RestartResult::Unconfirmed);
    }

#ifndef Q_OS_WIN
    void processExit() {
        QVERIFY(!updateProcessExited(QCoreApplication::applicationPid()));
        QVERIFY(!updateProcessExited(0));
        QProcess child;
        child.start("/bin/cat", QStringList{});
        QVERIFY(child.waitForStarted());
        const auto pid = child.processId();
        QVERIFY(!updateProcessExited(pid));
        child.closeWriteChannel();
        QVERIFY(child.waitForFinished());
        QVERIFY(updateProcessExited(pid));
    }

    void swap_data() {
        QTest::addColumn<bool>("replaced");
        QTest::newRow("failed launch") << false;
        QTest::newRow("external replacement") << true;
    }

    void swap() {
        QFETCH(bool, replaced);
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const auto candidate = root.filePath("new");
        const auto destination = root.filePath("installed");
        QVERIFY(QDir().mkdir(candidate));
        QVERIFY(QDir().mkdir(destination));
        QVERIFY(QFile(candidate + "/new").open(QIODevice::NewOnly | QIODevice::WriteOnly));
        QVERIFY(QFile(destination + "/old").open(QIODevice::NewOnly | QIODevice::WriteOnly));
        auto rollback = swapUpdate(candidate, destination);
        QVERIFY(rollback);
        QVERIFY(QFile::exists(destination + "/new"));
        QVERIFY(QFile::exists(candidate + "/old"));
        if (replaced) {
            QVERIFY(QDir().rename(destination, root.filePath("moved")));
            QVERIFY(QDir().mkdir(destination));
            QVERIFY(!rollback());
            QVERIFY(QFile::exists(candidate + "/old"));
        } else {
            QVERIFY(rollback());
            QVERIFY(QFile::exists(destination + "/old"));
            QVERIFY(QFile::exists(candidate + "/new"));
            QVERIFY(!rollback());
        }
    }
#endif
};
QTEST_GUILESS_MAIN(RollbackTests)
#include "rollback.moc"
