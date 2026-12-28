#include "reader.h"
#include "updates.h"
#include "release_reply.h"
#include <QtTest>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QQuickItem>

class Ui : public QObject {
    Q_OBJECT
    static QQuickItem *visualChild(QQuickItem *root,const QString &name){
        if(root->objectName()==name) return root;
        for(auto child:root->childItems())
            if(auto found=visualChild(child,name)) return found;
        return nullptr;
    }
private slots:
    void flow(){
        QCoreApplication::setApplicationVersion(READER_VERSION);
        QTemporaryDir dir;
        auto pages=new Pages;
        Reader reader(dir.path(),pages);
        ReleaseNetwork network;
        network.body=R"({"draft":false,"prerelease":false,"tag_name":"v9.0.0","body":"Тестовый выпуск"})";
        Updates updates(dir.path(),&network);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages",pages);
        engine.setInitialProperties({{"reader",QVariant::fromValue(&reader)},{"updates",QVariant::fromValue(&updates)}});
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
        auto updateButton=visualChild(window->contentItem(),"updatesButton");
        QVERIFY(updateButton);
        QTest::mouseClick(window,Qt::LeftButton,{},updateButton->mapToScene({15,15}).toPoint());
        QTRY_COMPARE(updates.version(),"9.0.0");
        QCOMPARE(network.requests,1);
        auto panel=window->findChild<QObject*>("updatePanel");
        QVERIFY(panel && panel->property("visible").toBool());
        auto automatic=visualChild(window->contentItem(),"autoUpdates");
        QVERIFY(automatic);
        QTest::mouseClick(window,Qt::LeftButton,{},automatic->mapToScene({12,12}).toPoint());
        QTRY_VERIFY(updates.automatic());
        auto dismiss=visualChild(window->contentItem(),"updateDismiss");
        auto action=visualChild(window->contentItem(),"updateAction");
        QVERIFY(dismiss && action);
        QTRY_COMPARE(dismiss->height(),action->height());
        QCOMPARE(dismiss->height(),40);
        QVERIFY(action->x()-dismiss->x()-dismiss->width()>=9);
        auto closeButton=visualChild(window->contentItem(),"closeUpdates");
        QVERIFY(closeButton);
        const auto size=window->size();
        for(const auto &target : {size,QSize(480,500)}){
            window->resize(target);
            QTRY_COMPARE(window->size(),target);
            // The close button must stay flush with the right edge of the padded content.
            const auto right=[&]{ return (window->width()+panel->property("width").toReal())/2
                                         -panel->property("rightPadding").toReal(); };
            QTRY_VERIFY(qAbs(closeButton->mapToScene({closeButton->width(),0}).x()-right())<=1);
            capture(target==size?"updates":"updates-small");
        }
        QTest::mouseClick(window,Qt::LeftButton,{},closeButton->mapToScene({15,15}).toPoint());
        window->resize(size);
        QTRY_COMPARE(window->size(),size);
        QTRY_VERIFY(!panel->property("visible").toBool());
        updates.setAutomatic(false);
        network.body=R"({"draft":false,"prerelease":false,"tag_name":"v0.0.1"})";
        QTest::mouseClick(window,Qt::LeftButton,{},updateButton->mapToScene({15,15}).toPoint());
        QCOMPARE(network.requests,1);
        auto refresh=visualChild(window->contentItem(),"refreshUpdates");
        QVERIFY(refresh && refresh->isVisible());
        network.status=429;
        QTest::mouseClick(window,Qt::LeftButton,{},refresh->mapToScene({15,15}).toPoint());
        QTRY_VERIFY(!updates.busy() && !updates.error().isEmpty());
        QCOMPARE(updates.version(),"9.0.0");
        network.status=200;
        QTest::mouseClick(window,Qt::LeftButton,{},refresh->mapToScene({15,15}).toPoint());
        QTRY_VERIFY(!updates.busy() && updates.version().isEmpty());
        QTRY_VERIFY(panel->property("visible").toBool() && !updates.busy());
        QCOMPARE(network.requests,3);
        capture("current");
        if(qEnvironmentVariableIsSet("READER_SCREENSHOTS")){
            reader.setTheme(1);
            capture("updates-night");
            reader.setTheme(2);
            capture("updates-sepia");
            reader.setTheme(0);
        }
        QTest::keyClick(window,Qt::Key_Escape);
        QTRY_VERIFY(!panel->property("visible").toBool());
        auto path=qEnvironmentVariable("READER_SAMPLE",QFINDTESTDATA("book.djvu"));
        QMimeData mime;
        mime.setUrls({QUrl::fromLocalFile(path)});
#if QT_VERSION >= QT_VERSION_CHECK(6,12,0)
        QPointF point(window->width()/2,140);
#else
        QPoint point(window->width()/2,140);
#endif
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
        auto settings=window->findChild<QQuickItem*>("display");
        QVERIFY(settings);
        QTest::mouseClick(window,Qt::LeftButton,{},settings->mapToScene({15,15}).toPoint());
        capture("settings");
        QMetaObject::invokeMethod(window->findChild<QObject*>("readingPanel"),"close");
        QTest::qWait(350);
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
        auto first=visualChild(window->contentItem(),"recent0");
        QVERIFY(first);
        auto search=visualChild(window->contentItem(),"search");
        QVERIFY(search);
        search->setProperty("text","no-match-000000");
        QTRY_VERIFY(!visualChild(window->contentItem(),"recent0"));
        search->setProperty("text","");
        QTRY_VERIFY(visualChild(window->contentItem(),"recent0"));
        first=visualChild(window->contentItem(),"recent0");
        reader.setTheme(1);
        capture("dark");
        reader.setTheme(2);
        capture("warm");
        reader.setTheme(0);
        QTest::mouseClick(window,Qt::LeftButton,{},first->mapToScene({80,30}).toPoint());
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        QCOMPARE(viewer()->property("page").toInt(),1);
        capture("resumed");
        QVERIFY(qAbs(reader.book["fraction"].toDouble()-.2)<.002);
        QMetaObject::invokeMethod(window,"leave");
        window->resize(500,660);
        reader.open(QUrl::fromLocalFile(QFINDTESTDATA("single.djvu")));
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        QVERIFY(!window->findChild<QQuickItem*>("contents")->isVisible());
        capture("compact");
        auto display=window->findChild<QQuickItem*>("display");
        QVERIFY(display);
        QTest::mouseClick(window,Qt::LeftButton,{},display->mapToScene({15,15}).toPoint());
        capture("compact-panel");
        QVERIFY(window->findChild<QObject*>("readingPanel")->property("opened").toBool());
        auto night=visualChild(window->contentItem(),"choiceНочь");
        QVERIFY(night);
        QTest::mouseClick(window,Qt::LeftButton,{},night->mapToScene({15,15}).toPoint());
        QCOMPARE(viewer()->property("tone").toInt(),1);
        auto slider=visualChild(window->contentItem(),"sliderЯркость");
        QVERIFY(slider);
        QTest::mouseClick(window,Qt::LeftButton,{},slider->mapToScene({slider->width()*.8,slider->height()/2}).toPoint());
        QVERIFY(viewer()->property("brightness").toInt()>0);
        QMetaObject::invokeMethod(window->findChild<QObject*>("readingPanel"),"close");
        QTest::qWait(350);
        QMetaObject::invokeMethod(window,"leave");
        QTest::qWait(150);
        QTRY_VERIFY(window->property("night").toBool());
        QCOMPARE(reader.theme,1);
        auto button=visualChild(window->contentItem(),"themeButton");
        QVERIFY(button);
        QTest::mouseClick(window,Qt::LeftButton,{},button->mapToScene({15,15}).toPoint());
        capture("theme-menu");
        QTRY_VERIFY(visualChild(window->contentItem(),"theme2"));
        auto sepia=visualChild(window->contentItem(),"theme2");
        QTest::mouseClick(window,Qt::LeftButton,{},sepia->mapToScene({15,15}).toPoint());
        QTRY_COMPARE(reader.theme,2);
        reader.open(QUrl::fromLocalFile(path));
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        QCOMPARE(viewer()->property("tone").toInt(),2);
        capture("sepia");
    }
    void comfort(){
        QTemporaryDir dir;
        auto pages=new Pages;
        Reader reader(dir.path(),pages);
        ReleaseNetwork network;
        network.body=R"({"draft":false,"prerelease":false,"tag_name":"v9.0.0"})";
        Updates updates(dir.path(),&network);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pages",pages);
        engine.setInitialProperties({{"reader",QVariant::fromValue(&reader)},{"updates",QVariant::fromValue(&updates)}});
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../ui/Main.qml")));
        QCOMPARE(engine.rootObjects().size(),1);
        auto window=qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        auto viewer=[&]{ return window->findChild<QQuickItem*>("viewer"); };
        auto book=QUrl::fromLocalFile(QFINDTESTDATA("book.djvu"));
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        auto v=viewer();
        auto scroll=v->findChild<QQuickItem*>("scroll");
        QVERIFY(scroll);
        v->setProperty("playing",true);
        updates.setAutomatic(true);
        updates.startup();
        auto notice=window->findChild<QObject*>("updateNotice");
        QTRY_VERIFY(notice && notice->property("visible").toBool());
        QTest::keyClick(window,Qt::Key_Escape);
        QTRY_VERIFY(!notice->property("visible").toBool());
        QVERIFY(viewer() && v->property("playing").toBool());
        QVERIFY(QMetaObject::invokeMethod(window,"showUpdates"));
        auto motion=v->findChild<QObject*>("autoScrollTimer");
        QVERIFY(motion && !motion->property("running").toBool());
        QCOMPARE(network.requests,1);
        auto later=visualChild(window->contentItem(),"updateDismiss");
        QVERIFY(later);
        QTest::mouseClick(window,Qt::LeftButton,{},later->mapToScene({15,15}).toPoint());
        QTRY_VERIFY(!window->property("updatePanelVisible").toBool());
        QVERIFY(v->property("playing").toBool());
        QVERIFY(QMetaObject::invokeMethod(v,"advance",Q_ARG(QVariant,1000)));
        QVERIFY(scroll->property("contentY").toDouble()>=40);
        v->setProperty("playing",false);
        QVERIFY(QMetaObject::invokeMethod(v,"configure",Q_ARG(QVariant,1),Q_ARG(QVariant,0),Q_ARG(QVariant,1)));
        QTest::keyClick(window,Qt::Key_Right);
        QCOMPARE(v->property("page").toInt(),1);
        QVERIFY(QMetaObject::invokeMethod(v,"configure",Q_ARG(QVariant,2),Q_ARG(QVariant,1),Q_ARG(QVariant,1)));
        QCOMPARE(v->property("first").toInt(),0);
        QTest::keyClick(window,Qt::Key_PageDown);
        QCOMPARE(v->property("first").toInt(),2);
        v->setProperty("playing",true);
        QVERIFY(QMetaObject::invokeMethod(v,"advance",Q_ARG(QVariant,20000)));
        QVERIFY(!v->property("playing").toBool());
        reader.setTheme(2);
        v->setProperty("trim",true);
        v->setProperty("brightness",12);
        v->setProperty("contrast",-10);
        v->setProperty("speed",75);
        v->setProperty("loupe",true);
        QTest::mouseMove(window,{480,360});
        QTest::qWait(250);
        if(qEnvironmentVariableIsSet("READER_SCREENSHOTS")) window->grabWindow().save("lens.png");
        QMetaObject::invokeMethod(window,"leave");
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QTRY_VERIFY(viewer() && viewer()->property("ready").toBool());
        v=viewer();
        QCOMPARE(v->property("page").toInt(),2);
        QCOMPARE(v->property("mode").toInt(),2);
        QCOMPARE(v->property("turns").toInt(),1);
        QCOMPARE(v->property("tone").toInt(),2);
        QCOMPARE(v->property("brightness").toInt(),12);
        QCOMPARE(v->property("contrast").toInt(),-10);
        QCOMPARE(v->property("speed").toInt(),75);
        QVERIFY(v->property("trim").toBool());
        QVERIFY(!v->property("loupe").toBool());
        QVERIFY(!v->property("playing").toBool());
        window->resize(500,660);
        auto fullButton=visualChild(window->contentItem(),"fullscreen");
        QVERIFY(fullButton);
        QTRY_VERIFY(fullButton->isVisible());
        QTRY_VERIFY(window->geometry().size()==QSize(500,660));
        QTRY_VERIFY(fullButton->mapToScene({fullButton->width(),0}).x()<=window->width());
        QTest::mouseClick(window,Qt::LeftButton,{},fullButton->mapToScene({15,15}).toPoint());
        QTRY_VERIFY(v->property("full").toBool());
        QVERIFY(!v->property("bars").toBool());
        QMetaObject::invokeMethod(v,"goBack");
        QTRY_VERIFY(!v->property("full").toBool());
    }
};
QTEST_MAIN(Ui)
#include "ui.moc"
