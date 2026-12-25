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
        auto b=Document::open(book,{});
        QVERIFY2(b->error.isEmpty(),qPrintable(b->error));
        QCOMPARE(b->ratios.size(),3);
        QCOMPARE(b->outline.size(),3);
        for(int i=0;i<3;i++) QCOMPARE(b->outline[i].toMap()["page"].toInt(),i);
        QCOMPARE(b->outline[1].toMap()["depth"].toInt(),1);
        auto first=b->render(0,100);
        QCOMPARE(first.size(),QSize(100,150));
        QVERIFY(first!=b->render(2,100));
        QVERIFY(b->render(3,100).isNull());
        QVERIFY(Document::open(single,{})->outline.isEmpty());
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
            r.save(1,.375,2,.25);
        }
        {
            Reader r(dir.path(),&p);
            r.resume();
            QTRY_VERIFY(!r.busy);
            QCOMPARE(r.book["page"].toInt(),1);
            QCOMPARE(r.book["fraction"].toDouble(),.375);
            QCOMPARE(r.book["zoom"].toDouble(),2.);
            QCOMPARE(r.book["horizontal"].toDouble(),.25);
            r.back();
        }
        Reader r(dir.path(),&p);
        r.resume();
        QVERIFY(!r.busy && r.book.isEmpty());
        r.open(single);
        QTRY_VERIFY(!r.busy);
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
        QVERIFY(!Document::open(QUrl::fromLocalFile(path),{})->error.isEmpty());
    }
};
QTEST_GUILESS_MAIN(Tests)
#include "test.moc"
