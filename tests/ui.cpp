#include "reader.h"
#include <QtTest>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QQuickItem>

class Ui : public QObject {
    Q_OBJECT
private slots:
    void flow(){
        QTemporaryDir dir;
        auto pages=new Pages;
        Reader reader(dir.path(),pages);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages",pages);
        engine.setInitialProperties({{"reader",QVariant::fromValue(&reader)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(),1);
        auto window=qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        QVERIFY(window);
        auto capture=[&](QString name){
            QTest::qWait(350);
            if(qEnvironmentVariableIsSet("READER_SCREENSHOTS"))
                window->grabWindow().save(name+".png");
        };
        capture("home");
        auto path=qEnvironmentVariable("READER_SAMPLE",QFINDTESTDATA("book.djvu"));
        QMimeData mime;
        mime.setUrls({QUrl::fromLocalFile(path)});
        QPoint point(window->width()/2,140);
        QDragEnterEvent enter(point,Qt::CopyAction,&mime,Qt::LeftButton,Qt::NoModifier);
        QCoreApplication::sendEvent(window,&enter);
        QVERIFY(enter.isAccepted());
        QDropEvent drop(point,Qt::CopyAction,&mime,Qt::LeftButton,Qt::NoModifier);
        QCoreApplication::sendEvent(window,&drop);
        QVERIFY(drop.isAccepted());
        QTRY_VERIFY_WITH_TIMEOUT(!reader.busy,15000);
        QVERIFY2(!reader.book.isEmpty(),qPrintable(reader.error));
        auto viewer=[&]{ return window->findChild<QQuickItem*>("viewer"); };
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        auto contents=window->findChild<QQuickItem*>("contents");
        QVERIFY(contents && contents->isVisible());
        capture("reader");
        QTest::mouseClick(window,Qt::LeftButton,{},contents->mapToScene({15,15}).toPoint());
        capture("toc");
        auto drawer=window->findChild<QObject*>("drawer");
        QVERIFY(drawer && drawer->property("opened").toBool());
        QTest::mouseClick(window,Qt::LeftButton,{},QPoint(65,126));
        QTRY_COMPARE(viewer()->property("page").toInt(),1);
        QTRY_VERIFY(!drawer->property("visible").toBool());
        QTest::qWait(400);
        QVERIFY(viewer());
        QVERIFY(QMetaObject::invokeMethod(viewer(),"jump",Q_ARG(QVariant,1),Q_ARG(QVariant,.2),Q_ARG(QVariant,0)));
        QCOMPARE(viewer()->property("page").toInt(),1);
        QMetaObject::invokeMethod(window,"leave");
        QVERIFY(reader.book.isEmpty());
        capture("history");
        QTest::mouseClick(window,Qt::LeftButton,{},QPoint(240,410));
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        QCOMPARE(viewer()->property("page").toInt(),1);
        QVERIFY(qAbs(reader.book["fraction"].toDouble()-.2)<.002);
        QMetaObject::invokeMethod(window,"leave");
        window->resize(360,660);
        reader.open(QUrl::fromLocalFile(QFINDTESTDATA("single.djvu")));
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        QVERIFY(!window->findChild<QQuickItem*>("contents")->isVisible());
        capture("mobile");
    }
};
QTEST_MAIN(Ui)
#include "ui.moc"
