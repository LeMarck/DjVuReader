#include "reader.h"
#include <QtTest>
#include <QQmlApplicationEngine>
#include <QQuickWindow>

class Tests : public QObject {
    Q_OBJECT
    QUrl book=QUrl::fromLocalFile(QFINDTESTDATA("book.djvu"));
    QUrl single=QUrl::fromLocalFile(QFINDTESTDATA("single.djvu"));
private slots:
    void decode(){
        auto b=Document::open(book);
        QVERIFY2(b->error.isEmpty(),qPrintable(b->error));
        QCOMPARE(b->ratios.size(),3);
        QCOMPARE(b->outline.size(),3);
        for(int i=0;i<3;i++) QCOMPARE(b->outline[i].toMap()["page"].toInt(),i);
        QCOMPARE(b->outline[1].toMap()["depth"].toInt(),1);
        auto first=b->render(0,100);
        QCOMPARE(first.size(),QSize(100,150));
        QVERIFY(first!=b->render(2,100));
        QVERIFY(b->render(3,100).isNull());
        QVERIFY(Document::open(single)->outline.isEmpty());
    }
    void display(){
        Pages p;
        auto doc=Document::open(book);
        p.setDocument(doc);
        auto image=[&](QString options){
            return p.requestImage("0/0/"+options,nullptr,{100,0});
        };
        auto normal=image("0/0/0");
        QVERIFY(!normal.isNull());
        QCOMPARE(normal,doc->render(0,100));
        p.setDocument({});
        QVERIFY(image("0/0/0").isNull());
        p.setDocument(doc);
        QCOMPARE(image("1/0/0").size(),QSize(101,67));
        QCOMPARE(image("2/0/0").pixel(99,149),normal.pixel(0,0));
        QVERIFY(p.requestImage("9/0",nullptr,{100,0}).isNull());
        QVERIFY(!image("0/1/0").isNull());
        auto night=image("0/0/1");
        auto sepia=image("0/0/2");
        auto lighter=image("0/0/0/30/0");
        QVERIFY(lighter!=normal);
        QVERIFY(image("0/0/0/0/-50")!=normal);
        for(int y=0;y<normal.height();++y){
            auto c=sepia.pixel(50,y);
            QVERIFY(qRed(c)>qGreen(c) && qGreen(c)>qBlue(c));
            QCOMPARE(qRed(normal.pixel(50,y))+qRed(night.pixel(50,y)),255);
        }
    }
    void theme(){
        QTemporaryDir dir;
        Pages p;
        QSettings(dir.filePath("session.ini"),QSettings::IniFormat).setValue("dark",true);
        {
            Reader r(dir.path(),&p);
            QCOMPARE(r.theme,1);
            r.setTheme(2);
        }
        Reader r(dir.path(),&p);
        QCOMPARE(r.theme,2);
        r.setTheme(-1);
        QCOMPARE(r.theme,2);
    }
    void session(){
        QTemporaryDir dir;
        Pages p;
        {
            Reader r(dir.path(),&p);
            r.resume();
            QVERIFY(!r.busy && r.book.isEmpty());
            r.open(book);
            QTRY_VERIFY(!r.busy);
            QCOMPARE(r.book["total"].toInt(),3);
            QVERIFY(r.book["display"].toMap().isEmpty());
            r.saveDisplay({{"mode",2},{"trim",true}});
            r.save(1,.375,2,.25);
        }
        {
            Reader r(dir.path(),&p);
            r.resume();
            QTRY_VERIFY(!r.busy);
            QCOMPARE(r.book["page"].toInt(),1);
            QCOMPARE(r.book["fraction"].toDouble(),.375);
            QCOMPARE(r.book["zoom"].toDouble(),2.);
            QCOMPARE(r.book["display"].toMap()["mode"].toInt(),2);
            QVERIFY(r.book["display"].toMap()["trim"].toBool());
            QCOMPARE(r.book["horizontal"].toDouble(),.25);
            r.back();
        }
        Reader r(dir.path(),&p);
        r.resume();
        QVERIFY(!r.busy && r.book.isEmpty());
        r.open(single);
        QTRY_VERIFY(!r.busy);
        QVERIFY(r.book["display"].toMap().isEmpty());
        r.back();
        QCOMPARE(r.recent().size(),2);
        QCOMPARE(r.recent().first().toMap()["url"].toUrl(),single);
        r.open(book);
        QTRY_VERIFY(!r.busy);
        QCOMPARE(r.book["page"].toInt(),1);
        r.back();
        r.forget(book.toLocalFile());
        QCOMPARE(r.recent().size(),1);
        QVERIFY(QFile::exists(book.toLocalFile()));
        r.open(book);
        QTRY_VERIFY(!r.busy);
        QVERIFY(r.book["display"].toMap().isEmpty());
    }
    void missing(){
        QTemporaryDir dir;
        Pages p;
        QString path=dir.filePath("Книга 1.djvu");
        QVERIFY(QFile::copy(book.toLocalFile(),path));
        {
            Reader r(dir.path(),&p);
            r.open(QUrl::fromLocalFile(path));
            QTRY_VERIFY(!r.busy);
            QCOMPARE(r.book["title"].toString(),QString("Книга 1.djvu"));
        }
        QVERIFY(QFile::remove(path));
        Reader r(dir.path(),&p);
        r.resume();
        QTRY_VERIFY(!r.busy);
        QVERIFY(!r.error.isEmpty() && r.book.isEmpty());
        r.resume();
        QVERIFY(!r.busy);
        QFile invalid(path);
        QVERIFY(invalid.open(QIODevice::WriteOnly));
        invalid.write("AT&TFORMxxxx");
        invalid.close();
        QVERIFY(!Document::open(QUrl::fromLocalFile(path))->error.isEmpty());
    }
};
QTEST_GUILESS_MAIN(Tests)
#include "test.moc"
