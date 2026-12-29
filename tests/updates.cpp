#include "updates.h"
#include "installer.h"
#include "release_reply.h"
#include <QtTest>
#include <QLocalSocket>

class UpdateTests : public QObject {
    Q_OBJECT
    using Package = Release::Package;
    static QByteArray response(const QString &name={}, const QString &host="github.com"){
        const QString url = "https://"+host+"/LeMarck/DjVuReader/releases/download/v1.10.0/"+name;
        return QJsonDocument(QJsonObject{
            {"tag_name","v1.10.0"},{"draft",false},{"prerelease",false},
            {"body","- Изменения\r\n\r\n## Скачать\r\nlinks"},
            {"assets",QJsonArray{QJsonObject{{"name",name},{"state","uploaded"},{"digest","sha256:"+QString(64,QChar(97))},{"size",512},{"browser_download_url",url}}}}
        }).toJson(QJsonDocument::Compact);
    }
private slots:
    void restart(){
        for(auto result : {LaunchResult::Failed,LaunchResult::Started,LaunchResult::TimedOut}){
            for(bool signal : {false,true}){
                QLocalServer server;
                QVERIFY(server.listen(QUuid::createUuid().toString(QUuid::Id128)));
                QLocalSocket client;
                if(signal && result!=LaunchResult::Started){
                    client.connectToServer(server.serverName());
                    QTRY_VERIFY(server.hasPendingConnections());
                }
                QList<RestartResult> outcomes;
                awaitRestart(&server,result,signal?3000:10,[&](RestartResult r){ outcomes.append(r); });
                if(signal && result==LaunchResult::Started) client.connectToServer(server.serverName());
                QTRY_COMPARE(outcomes.size(),1);
                QCOMPARE(outcomes.first(),signal ? RestartResult::Confirmed :
                    result==LaunchResult::Failed ? RestartResult::Failed : RestartResult::Unconfirmed);
                QVERIFY(!server.isListening());
            }
        }
    }
    void versions(){
        const auto data = response();
        const auto newer = Release::parse(data,"1.9.9",Package::Other);
        QCOMPARE(newer.version,"1.10.0");
        QCOMPARE(newer.notes,"- Изменения");
        QVERIFY(newer.download.isEmpty());
        for(const auto &installed : {"1.10.0","2.0.0"}){
            auto r = Release::parse(data,installed,Package::Other);
            QVERIFY(r.version.isEmpty() && r.error.isEmpty());
        }
        for(const auto &bad : {QByteArray("{}"), QByteArray("invalid"),
             response().replace("\"draft\":false","\"draft\":true"),
             response().replace("\"prerelease\":false","\"prerelease\":true"), response().replace("v1.10.0","v1.10.0-beta"),
             response().replace("v1.10.0","v1.10.0/other")}){
            auto r = Release::parse(bad,"1.0.0",Package::Other);
            QVERIFY(!r.error.isEmpty() && r.download.isEmpty());
        }
    }
    void assets(){
        const QMap<Package,QString> expected{
            {Package::Setup,"DjVuReader-1.10.0-Windows-x64-Setup.exe"},
            {Package::Portable,"DjVuReader-1.10.0-Windows-x64.zip"},
            {Package::Mac,"DjVuReader-1.10.0-macOS-arm64.dmg"},
            {Package::AppImage,"DjVuReader-1.10.0-x86_64.AppImage"},
            {Package::Debian,"djvureader_1.10.0-1_amd64.deb"}};
        for(auto it=expected.begin();it!=expected.end();++it){
            auto parse=[&](QByteArray data){return Release::parse(data,"1.1.3",it.key());};
            QCOMPARE(parse(response(it.value())).download.fileName(),it.value());
            QVERIFY(parse(response(it.value())).verifiable());
            QVERIFY(!parse(response(it.value()).replace("sha256:","md5:")).verifiable());
            QVERIFY(!parse(response(it.value()).replace("512","0")).verifiable());
            QVERIFY(parse(response(it.value(),"example.org")).download.isEmpty());
            QVERIFY(parse(response(it.value()).replace("uploaded","new")).download.isEmpty());
            QVERIFY(parse(response("wrong.zip")).download.isEmpty());
        }
    }
    void verifyDownload_data(){
        QTest::addColumn<QByteArray>("bytes");
        QTest::addColumn<bool>("cancel");
        QTest::addColumn<bool>("valid");
        QTest::newRow("valid") << QByteArray("reader") << false << true;
        QTest::newRow("truncated") << QByteArray("read") << false << false;
        QTest::newRow("oversized") << QByteArray("reader!") << false << false;
        QTest::newRow("corrupt") << QByteArray("Reader") << false << false;
        QTest::newRow("cancel") << QByteArray("reader") << true << false;
    }
    void verifyDownload(){
        QFETCH(QByteArray,bytes);
        QFETCH(bool,cancel);
        QFETCH(bool,valid);
        ReleaseNetwork net;
        net.body=bytes;
        Release info;
        info.download=QUrl("https://github.com/LeMarck/DjVuReader/releases/download/v1.1.3/test.zip");
        info.size=6;
        info.digest=QCryptographicHash::hash("reader",QCryptographicHash::Sha256);
        Installer job(nullptr);
        QList<Installer::Phase> phases;
        connect(&job,&Installer::changed,this,[&]{ phases.append(job.phase); });
        QSignalSpy verified(&job,&Installer::verified);
        QSignalSpy done(&job,&Installer::finished);
        job.fetch(&net,info);
        if(cancel) job.cancel();
        QTRY_COMPARE(verified.count()+done.count(),1);
        QCOMPARE(verified.count(),valid?1:0);
        QCOMPARE(phases.contains(Installer::Installing),valid);
        if(valid){
            QCOMPARE(job.progress,100);
            QCOMPARE(phases,QList<Installer::Phase>({Installer::Downloading,Installer::Verifying,Installer::Installing}));
        }
        else QCOMPARE(done.first().first().toString().isEmpty(),cancel);
    }
    void everyStartup(){
        QTemporaryDir dir;
        QSettings prefs(dir.filePath("session.ini"),QSettings::IniFormat);
        prefs.setValue("updates/lastAttempt",QDateTime::currentSecsSinceEpoch());
        QCoreApplication::setApplicationVersion("1.1.4");
        ReleaseNetwork net;
        net.body=response();
        // Reopen the same profile immediately after an offline launch and
        // again after dismissing the offer without installing.
        for(int launch=1;launch<=3;++launch){
            net.status=launch==1 ? 0 : 200;
            Updates u(dir.path(),&net);
            QSignalSpy offered(&u,&Updates::available);
            u.startup();
            QTRY_VERIFY(!u.busy());
            QCOMPARE(net.requests,launch);
            QCOMPARE(offered.count(),launch==1 ? 0 : 1);
            QVERIFY(!u.transferring());
            QVERIFY(!prefs.contains("updates/lastAttempt"));
        }
    }
    void previousPreference(){
        for(bool enabled : {false,true}){
            QTemporaryDir dir;
            QSettings prefs(dir.filePath("session.ini"),QSettings::IniFormat);
            prefs.setValue("updates/automatic",enabled);
            ReleaseNetwork net;
            Updates u(dir.path(),&net);
            u.startup();
            QTRY_VERIFY(!u.busy());
            QCOMPARE(net.requests,1);
            QVERIFY(!prefs.contains("updates/automatic"));
        }
    }
    void requests(){
        QTemporaryDir dir;
        ReleaseNetwork net;
        net.body = response();
        QCoreApplication::setApplicationVersion("1.1.3");
        Updates u(dir.path(),&net);
        QSignalSpy offered(&u,&Updates::available);
        u.startup();
        u.check();
        QVERIFY(u.busy());
        QCOMPARE(net.requests,1);
        QCOMPARE(net.url,QUrl("https://api.github.com/repos/LeMarck/DjVuReader/releases/latest"));
        QTRY_VERIFY(!u.busy());
        QCOMPARE(offered.count(),1);
        QCOMPARE(u.version(),"1.10.0");
        for(int code : {0,302,403,429,500}){
            net.status=code;
            u.check();
            QTRY_VERIFY(!u.busy());
            QVERIFY(!u.error().isEmpty());
            QCOMPARE(u.version(),"1.10.0");
            QCOMPARE(u.notes(),"- Изменения");
            QCOMPARE(offered.count(),1);
        }
        net.status=200;
        net.body.replace("1.10.0","1.1.2");
        u.check();
        QTRY_VERIFY(!u.busy());
        QVERIFY(u.error().isEmpty() && u.version().isEmpty());
    }
};
QTEST_GUILESS_MAIN(UpdateTests)
#include "updates.moc"
