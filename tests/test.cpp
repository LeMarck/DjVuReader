#include "reader.h"
#include "textfixture.h"
#include <QtTest>
#include <QSqlQuery>
#include <QQmlApplicationEngine>
#include <QQuickWindow>

class Tests : public QObject {
    Q_OBJECT
    QUrl book = QUrl::fromLocalFile(QFINDTESTDATA("book.djvu"));
    QUrl single = QUrl::fromLocalFile(QFINDTESTDATA("single.djvu"));
private slots:
    void changedOnDisk() {
        QTemporaryDir dir;
        const auto path = dir.filePath("watch.djvu");
        QVERIFY(QFile::copy(single.toLocalFile(), path));
        DocumentWatch watch;
        int changes = 0;
        watch.onChange = [&] { ++changes; };
        watch.watch(path);
        QSaveFile replacement(path);
        QVERIFY(replacement.open(QIODevice::WriteOnly));
        QVERIFY(replacement.write("new document") > 0);
        QVERIFY(replacement.commit());
        QTRY_COMPARE(changes, 1);
        QFile file(path);
        QVERIFY(file.open(QIODevice::Append));
        QVERIFY(file.write("more") > 0);
        file.close();
        QTRY_COMPARE(changes, 2);
        watch.watch({});
        QVERIFY(file.remove());
        QTest::qWait(550);
        QCOMPARE(changes, 2);
    }

    void preferences() {
        QTemporaryDir dir;
        Pages pages;
        {
            Reader reader(dir.path(), &pages);
            QCOMPARE(reader.language, 0);
            QCOMPARE(reader.english(), Reader::systemEnglish(QLocale::system().uiLanguages()));
            QVERIFY(Reader::systemEnglish({"en-GB", "ru"}));
            QVERIFY(!Reader::systemEnglish({"fr", "ru-RU", "en"}));
            QVERIFY(Reader::systemEnglish({"de"}));
            QVERIFY(!reader.startInLibrary);
            reader.setLanguage(2);
            reader.setLanguage(-1);
            reader.setLanguage(3);
            reader.setStartInLibrary(true);
            reader.open(book);
            QTRY_VERIFY(!reader.busy);
            QCOMPARE(reader.book["total"].toInt(), 3);
            reader.save(1, .2, 1, 0);
        }
        {
            Reader reader(dir.path(), &pages);
            QCOMPARE(reader.language, 2);
            QVERIFY(reader.english());
            QVERIFY(reader.startInLibrary);
            reader.resume();
            QVERIFY(!reader.busy && reader.book.isEmpty());
            QCOMPARE(reader.recent().size(), 1);
            reader.open(book);
            QTRY_VERIFY(!reader.busy);
            QCOMPARE(reader.book["page"].toInt(), 1);
            reader.setStartInLibrary(false);
            reader.setLanguage(0);
        }
        {
            Reader reader(dir.path(), &pages);
            QCOMPARE(reader.language, 0);
            reader.resume();
            QTRY_VERIFY(!reader.busy);
            QCOMPARE(reader.book["page"].toInt(), 1);
        }
        // A pre-tabs profile contains only the last book.
        QSettings(dir.filePath("session.ini"), QSettings::IniFormat).remove("openTabs");
        QSettings(dir.filePath("session.ini"), QSettings::IniFormat).remove("language");
        Reader upgraded(dir.path(), &pages);
        QCOMPARE(upgraded.language, 1);
        QVERIFY(!upgraded.english());
        upgraded.resume();
        QTRY_VERIFY(!upgraded.busy);
        QCOMPARE(upgraded.property("tabs").toList().size(), 1);
        QCOMPARE(upgraded.book["page"].toInt(), 1);
    }
    void properties() {
        QTemporaryDir dir;
        QFile file(dir.filePath("text.djvu"));
        QVERIFY(writeTextFixture(single.toLocalFile(), file.fileName()));
        auto doc = Document::open(QUrl::fromLocalFile(file.fileName()));
        QVERIFY2(doc->error.isEmpty(), qPrintable(doc->error));
        auto details = doc->properties(0);
        QCOMPARE(details["fields"].toMap()["Title"].toString(), QStringLiteral("Example"));
        QCOMPARE(details["text"].toString(), QStringLiteral("Есть"));
        Pages pages;
        Reader reader(dir.path(), &pages);
        reader.openPrivate(QUrl::fromLocalFile(file.fileName()));
        QTRY_VERIFY(!reader.busy);
        QVERIFY2(reader.error.isEmpty(), qPrintable(reader.error));
        QSignalSpy spy(&reader, &Reader::linksReady);
        reader.requestLinks(0);
        QTRY_COMPARE(spy.size(), 1);
        auto links = spy.first().at(2).toList();
        QCOMPARE(links.size(), 3);
        auto link = links.first().toMap();
        QCOMPARE(link.value("target").toInt(), 0);
        QCOMPARE(link.value("x").toDouble(), .1);
        QCOMPARE(link.value("y").toDouble(), .4);
        QCOMPARE(link.value("width").toDouble(), .2);
        QCOMPARE(link.value("height").toDouble(), .4);
        auto oval = links.at(1).toMap();
        QCOMPARE(oval.value("shape").toString(), "oval");
        QCOMPARE(oval.value("x").toDouble(), .4);
        QCOMPARE(oval.value("y").toDouble(), .4);
        QCOMPARE(oval.value("width").toDouble(), .2);
        QCOMPARE(oval.value("height").toDouble(), .4);
        auto triangle = links.at(2).toMap();
        QCOMPARE(triangle.value("shape").toString(), "poly");
        QCOMPARE(triangle.value("x").toDouble(), .7);
        QCOMPARE(triangle.value("y").toDouble(), .4);
        QCOMPARE(triangle.value("width").toDouble(), .2);
        QCOMPARE(triangle.value("height").toDouble(), .4);
        const auto points = triangle.value("points").toList();
        QCOMPARE(points.size(), 3);
        QCOMPARE(points.first().toMap().value("x").toDouble(), .7);
        QCOMPARE(points.first().toMap().value("y").toDouble(), .8);
        QCOMPARE(points.last().toMap().value("x").toDouble(), .8);
        QCOMPARE(points.last().toMap().value("y").toDouble(), .4);
        auto check = [&](bool matchCase, bool whole, int expected) {
            reader.search("кот", matchCase, whole);
            QCOMPARE(reader.searchState(), "searching");
            QTRY_COMPARE(reader.searchState(), "ready");
            QCOMPARE(reader.matches().size(), expected);
        };
        check(false, false, 4);
        check(true, false, 3);
        check(false, true, 3);
        check(true, true, 2);
        reader.search("лиса", false, false);
        reader.search("белый   кот", false, false);
        QTRY_COMPARE(reader.searchState(), "ready");
        QCOMPARE(reader.matches().size(), 1);
        auto match = reader.matches().first().toMap();
        QCOMPARE(match.value("text").toString(), "Белый кот");
        QCOMPARE(match.value("after").toString(), ".");
        const auto rects = match.value("rects").toList();
        QCOMPARE(rects.size(), 2);
        QCOMPARE(rects.first().toMap().value("x").toDouble(), .58);
        QCOMPARE(rects.first().toMap().value("y").toDouble(), .2);
        reader.search("лиса", false, false);
        QTRY_COMPARE(reader.searchState(), "ready");
        QVERIFY(reader.matches().isEmpty());
        reader.search("кот", false, false);
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        QCOMPARE(reader.searchState(), "idle");
        QCOMPARE(reader.book["labels"].toStringList(), QStringList({"", "", ""}));
        reader.search("кот", false, false);
        QTRY_COMPARE(reader.searchState(), "noText");
        reader.back();
        QCOMPARE(reader.searchState(), "idle");

        // INFO orientation 6 is one quarter turn counterclockwise.
        QVERIFY(file.open(QIODevice::ReadOnly));
        QByteArray data = file.readAll();
        file.close();
        data[33] = 6;
        QFile rotated(dir.filePath("rotated.djvu"));
        QVERIFY(rotated.open(QIODevice::WriteOnly));
        QCOMPARE(rotated.write(data), data.size());
        rotated.close();
        auto turned = Document::open(QUrl::fromLocalFile(rotated.fileName()));
        QVERIFY(turned->error.isEmpty());
        std::atomic_bool cancelled{false};
        auto found = turned->search("Белый", false, false, cancelled);
        QCOMPARE(found.matches.size(), 1);
        auto boxes = found.matches.first().toMap().value("rects").toList();
        QCOMPARE(boxes.size(), 1);
        auto box = boxes.first().toMap();
        QCOMPARE(box.value("x").toDouble(), .2);
        QCOMPARE(box.value("y").toDouble(), .28);

        // DjVuLibre exposes an empty page for text chunks without any zone tree.
        data[33] = 1;
        data.truncate(data.indexOf("TXTa") + 4);
        data += QByteArray::fromHex("00000007000004") + "Book";
        data += char(0);
        QDataStream update(&data, QIODevice::ReadWrite);
        QVERIFY(update.device()->seek(8));
        update << quint32(data.size() - 12);
        QFile plain(dir.filePath("plain.djvu"));
        QVERIFY(plain.open(QIODevice::WriteOnly));
        QCOMPARE(plain.write(data), data.size());
        plain.close();
        auto noZones = Document::open(QUrl::fromLocalFile(plain.fileName()));
        QVERIFY(noZones->error.isEmpty());
        QCOMPARE(noZones->search("book", false, false, cancelled).state, "noText");
    }
    void skippedOutlineParent() {
        auto doc = Document::open(QUrl::fromLocalFile(QFINDTESTDATA("outline.djvu")));
        QVERIFY2(doc->error.isEmpty(), qPrintable(doc->error));
        // A (#1), skipped heading (no link) -> B (#2) -> C (#3).
        QCOMPARE(doc->outline.size(), 3);
        QCOMPARE(doc->outline[0].toMap()["depth"].toInt(), 0);
        QCOMPARE(doc->outline[1].toMap()["depth"].toInt(), 0);
        QCOMPARE(doc->outline[2].toMap()["depth"].toInt(), 1);
    }
    void decode() {
        auto b = Document::open(book);
        QVERIFY2(b->error.isEmpty(), qPrintable(b->error));
        QCOMPARE(b->ratios.size(), 3);
        QCOMPARE(b->outline.size(), 3);
        auto details = b->properties(0);
        QVERIFY(details["width"].toInt() > 0 && details["dpi"].toInt() > 0);
        QCOMPARE(details["height"].toInt() * 2, details["width"].toInt() * 3);
        QCOMPARE(details["text"].toString(), QStringLiteral("Нет"));
        QVERIFY(b->properties(3).isEmpty());
        for (int i = 0; i < 3; i++)
            QCOMPARE(b->outline[i].toMap()["page"].toInt(), i);
        QCOMPARE(b->outline[1].toMap()["depth"].toInt(), 1);
        auto first = b->render(0, 100);
        QCOMPARE(first.size(), QSize(100, 150));
        QVERIFY(first != b->render(2, 100));
        QVERIFY(b->render(3, 100).isNull());
        QVERIFY(Document::open(single)->outline.isEmpty());
    }
    void display() {
        Pages p;
        auto doc = Document::open(book);
        p.setDocument(doc);
        auto image = [&](const QString &options) {
            return p.requestImage("0/0/" + options, nullptr, {100, 0});
        };
        auto normal = image("0/0/0");
        QVERIFY(!normal.isNull());
        QCOMPARE(normal, doc->render(0, 100));
        p.setDocument({});
        QVERIFY(image("0/0/0").isNull());
        p.setDocument(doc);
        QCOMPARE(image("1/0/0").size(), QSize(101, 67));
        QCOMPARE(image("2/0/0").pixel(99, 149), normal.pixel(0, 0));
        QVERIFY(p.requestImage("9/0", nullptr, {100, 0}).isNull());
        QSignalSpy crops(&p, &Pages::cropReady);
        QVERIFY(!image("1/1/0").isNull());
        QCOMPARE(crops.size(), 1);
        QCOMPARE(crops.first().at(2).toInt(), 1);
        auto crop = crops.first().at(4).toRectF();
        QVERIFY(crop.isValid());
        QVERIFY(QRectF(0, 0, 1, 1).contains(crop));
        auto night = image("0/0/1");
        auto lighter = image("0/0/0/30/0");
        QVERIFY(lighter != normal);
        QVERIFY(image("0/0/0/0/-50") != normal);
        for (int y = 0; y < normal.height(); ++y) {
            const int gray = qGray(normal.pixel(50, y));
            QCOMPARE(qRed(night.pixel(50, y)), 27 + 205 * (255 - gray) / 255);
        }
    }
    void layersAndTone() {
        // A bitonal scan followed by a 32x32 RGB gradient encoded with c44.
        auto doc = Document::open(QUrl::fromLocalFile(QFINDTESTDATA("mixed.djvu")));
        QVERIFY2(doc->error.isEmpty(), qPrintable(doc->error));
        Pages pages;
        pages.setDocument(doc);
        QSignalSpy missing(&pages, &Pages::layerMissing);
        auto scan = pages.requestImage("0/0/0/0/0", nullptr, {64, 0});
        QVERIFY(!scan.isNull());
        QCOMPARE(pages.requestImage("0/0/0/0/0/0/0/3", nullptr, {64, 0}), scan);
        QCOMPARE(missing.size(), 1);
        QCOMPARE(missing.first().at(2).toInt(), 3);
        auto photo = doc->render(1, 64);
        QVERIFY(!photo.isNull());
        QCOMPARE(pages.requestImage("0/1/0/0/0/0/0/3", nullptr, {64, 0}), photo);
        QCOMPARE(missing.size(), 1);
        for (int layer : {1, 2}) {
            bool fallback = false;
            QCOMPARE(doc->render(1, 64, layer, &fallback), photo);
            QVERIFY(fallback);
            QCOMPARE(doc->render(0, 64, layer, &fallback), scan);
            QVERIFY(!fallback);
        }
        auto corrected = [&](int gamma, int temperature) {
            return pages.requestImage(QString("0/1/0/0/0/0/0/0/%1/%2").arg(gamma).arg(temperature), nullptr,
                                      {64, 0});
        };
        QCOMPARE(corrected(100, 0), photo);
        auto night = pages.requestImage("0/1/0/0/1", nullptr, {64, 0});
        int preserved = 0;
        for (int y = 0; y < photo.height(); ++y)
            for (int x = 0; x < photo.width(); ++x) {
                auto pixel = photo.pixel(x, y);
                if (qAbs(qRed(pixel) - qBlue(pixel)) >= 64) {
                    QCOMPARE(night.pixel(x, y), pixel);
                    ++preserved;
                }
            }
        QVERIFY(preserved > 0);
        const auto middle = photo.pixel(32, 32);
        QVERIFY(qRed(corrected(150, 0).pixel(32, 32)) > qRed(middle));
        QVERIFY(qRed(corrected(50, 0).pixel(32, 32)) < qRed(middle));
        QVERIFY(qBlue(corrected(100, 100).pixel(32, 32)) < qBlue(middle));
        QVERIFY(qRed(corrected(100, -100).pixel(32, 32)) < qRed(middle));
    }
    void migration() {
        Pages p;
        for (int old : {-1, 0, 1, 2}) {
            QTemporaryDir dir;
            if (old >= 0)
                QSettings(dir.filePath("session.ini"), QSettings::IniFormat).setValue("theme", old);
            for (int launch = 0; launch < 2; ++launch) {
                Reader r(dir.path(), &p);
                QCOMPARE(r.theme, old < 0 ? 2 : old);
            }
        }
        QTemporaryDir existing;
        QFile db(existing.filePath("books.sqlite"));
        QVERIFY(db.open(QIODevice::WriteOnly));
        db.close();
        Reader upgraded(existing.path(), &p);
        QCOMPARE(upgraded.theme, 0);
    }
    void thumbnailColumns() {
        QTemporaryDir dir;
        Pages p;
        {
            Reader r(dir.path(), &p);
            QCOMPARE(r.thumbnailColumns, 2);
            QSignalSpy changes(&r, &Reader::thumbnailColumnsChanged);
            QVERIFY(r.setProperty("thumbnailColumns", 1));
            QCOMPARE(r.thumbnailColumns, 1);
            r.setThumbnailColumns(3);
            r.setThumbnailColumns(3);
            r.setThumbnailColumns(0);
            r.setThumbnailColumns(4);
            QCOMPARE(r.thumbnailColumns, 3);
            QCOMPARE(changes.count(), 2);
        }
        {
            Reader r(dir.path(), &p);
            QCOMPARE(r.thumbnailColumns, 3);
        }
        QSettings(dir.filePath("session.ini"), QSettings::IniFormat).setValue("thumbnailColumns", 4);
        Reader restored(dir.path(), &p);
        QCOMPARE(restored.thumbnailColumns, 2);
    }
    void theme() {
        QTemporaryDir dir;
        Pages p;
        QSettings(dir.filePath("session.ini"), QSettings::IniFormat).setValue("dark", true);
        {
            Reader r(dir.path(), &p);
            QCOMPARE(r.theme, 1);
            r.setTheme(2);
        }
        Reader r(dir.path(), &p);
        QCOMPARE(r.theme, 2);
        r.setTheme(-1);
        QCOMPARE(r.theme, 2);
    }
    void session() {
        QTemporaryDir dir;
        Pages p;
        {
            Reader r(dir.path(), &p);
            r.resume();
            QVERIFY(!r.busy && r.book.isEmpty());
            r.open(book);
            QTRY_VERIFY(!r.busy);
            QCOMPARE(r.book["total"].toInt(), 3);
            QVERIFY(r.book["display"].toMap().isEmpty());
            r.saveDisplay({{"mode", 2}, {"trim", true}});
            r.save(1, .375, .5, .25);
        }
        {
            Reader r(dir.path(), &p);
            r.resume();
            QTRY_VERIFY(!r.busy);
            QCOMPARE(r.book["page"].toInt(), 1);
            QCOMPARE(r.book["fraction"].toDouble(), .375);
            QCOMPARE(r.book["zoom"].toDouble(), .5);
            QCOMPARE(r.book["display"].toMap()["mode"].toInt(), 2);
            QVERIFY(r.book["display"].toMap()["trim"].toBool());
            QCOMPARE(r.book["horizontal"].toDouble(), .25);
            r.back();
        }
        Reader r(dir.path(), &p);
        r.resume();
        QVERIFY(!r.busy && r.book.isEmpty());
        r.open(single);
        QTRY_VERIFY(!r.busy);
        QVERIFY(r.book["display"].toMap().isEmpty());
        r.back();
        QCOMPARE(r.recent().size(), 2);
        QCOMPARE(r.recent().first().toMap()["url"].toUrl(), single);
        QVERIFY(r.recentPaths(0).isEmpty());
        QCOMPARE(r.recentPaths(1), QStringList{single.toLocalFile()});
        QCOMPARE(r.recentPaths(5), QStringList({single.toLocalFile(), book.toLocalFile()}));
        r.open(book);
        QTRY_VERIFY(!r.busy);
        QCOMPARE(r.book["page"].toInt(), 1);
        r.back();
        r.forget(book.toLocalFile());
        QCOMPARE(r.recent().size(), 1);
        QVERIFY(QFile::exists(book.toLocalFile()));
        r.open(book);
        QTRY_VERIFY(!r.busy);
        QVERIFY(r.book["display"].toMap().isEmpty());
    }
    void tabSession() {
        QTemporaryDir dir;
        Pages pages;
        {
            Reader reader(dir.path(), &pages);
            reader.open(book);
            QTRY_VERIFY(!reader.busy);
            reader.save(2, .375, 1.5, .25);
            reader.saveDisplay({{"trim", true}});
            reader.open(single);
            QTRY_VERIFY(!reader.busy);
            reader.save(0, .125, 2., .5);
            reader.saveDisplay({{"mode", 2}});
            // Reopening a file activates its existing tab, preserving tab order.
            reader.open(book);
            QTRY_VERIFY(!reader.busy);
            QCOMPARE(reader.property("tabs").toList().size(), 2);
            QCOMPARE(reader.property("activeTab").toInt(), 0);
            QCOMPARE(reader.book.value("page").toInt(), 2);
            QCOMPARE(reader.book.value("zoom").toDouble(), 1.5);
            QVERIFY(reader.book.value("display").toMap().value("trim").toBool());
        }
        {
            Reader reader(dir.path(), &pages);
            reader.resume();
            QTRY_VERIFY(!reader.busy);
            const auto tabs = reader.property("tabs").toList();
            QCOMPARE(tabs.size(), 2);
            QCOMPARE(tabs[0].toMap().value("path").toString(), book.toLocalFile());
            QCOMPARE(tabs[1].toMap().value("path").toString(), single.toLocalFile());
            QCOMPARE(reader.property("activeTab").toInt(), 0);
            QCOMPARE(reader.book.value("fraction").toDouble(), .375);
            QCOMPARE(reader.book.value("horizontal").toDouble(), .25);
            reader.selectTab(1);
            QTRY_VERIFY(!reader.busy);
            QCOMPARE(reader.book.value("url").toUrl(), single);
            QCOMPARE(reader.book.value("zoom").toDouble(), 2.);
            QCOMPARE(reader.book.value("display").toMap().value("mode").toInt(), 2);
            reader.closeTab(0);
            QTRY_VERIFY(!reader.busy);
            QCOMPARE(reader.property("activeTab").toInt(), 0);
            QCOMPARE(reader.book.value("url").toUrl(), single);
            QCOMPARE(reader.recent().size(), 2);
            reader.back();
            QCOMPARE(reader.property("activeTab").toInt(), -1);
            QCOMPARE(reader.property("tabs").toList().size(), 1);
        }
        Reader next(dir.path(), &pages);
        next.resume();
        QVERIFY(!next.busy && next.book.isEmpty());
        QVERIFY(next.property("tabs").toList().isEmpty());
    }

    void privateTabs() {
        QTemporaryDir dir;
        Pages pages;
        {
            Reader reader(dir.path(), &pages);
            reader.open(book);
            QTRY_VERIFY(!reader.busy);
            reader.save(1, .25, 1.5, 0);
            reader.openPrivate(book);
            QTRY_VERIFY(!reader.busy);
            reader.save(2, .5, 2., 0);
            const auto tabs = reader.property("tabs").toList();
            QCOMPARE(tabs.size(), 2);
            QVERIFY(!tabs[0].toMap().value("privateBook").toBool());
            QVERIFY(tabs[1].toMap().value("privateBook").toBool());
            reader.selectTab(0);
            QTRY_VERIFY(!reader.busy);
            QCOMPARE(reader.book.value("page").toInt(), 1);
            reader.selectTab(1);
            QTRY_VERIFY(!reader.busy);
            QCOMPARE(reader.book.value("page").toInt(), 2);
            QCOMPARE(reader.book.value("zoom").toDouble(), 2.);
            reader.openPrivate(single);
            QTRY_VERIFY(!reader.busy);
            QVERIFY(reader.privateBook);
            QCOMPARE(reader.recent().size(), 1);
        }
        QSettings settings(dir.filePath("session.ini"), QSettings::IniFormat);
        QCOMPARE(settings.value("openTabs").toStringList(), QStringList{book.toLocalFile()});
        QCOMPARE(settings.value("last").toString(), book.toLocalFile());
        Reader next(dir.path(), &pages);
        next.resume();
        QTRY_VERIFY(!next.busy);
        QCOMPARE(next.property("tabs").toList().size(), 1);
        QVERIFY(!next.privateBook);
        QCOMPARE(next.book.value("url").toUrl(), book);
        QCOMPARE(next.book.value("page").toInt(), 1);
        QCOMPARE(next.book.value("zoom").toDouble(), 1.5);
    }

    void failedTabInBatch() {
        QTemporaryDir dir;
        Pages pages;
        const auto last = dir.filePath("Последняя книга.djvu");
        QVERIFY(QFile::copy(single.toLocalFile(), last));
        QFile broken(dir.filePath("broken.djvu"));
        QVERIFY(broken.open(QIODevice::WriteOnly));
        QCOMPARE(broken.write("not a document"), 14);
        broken.close();
        {
            Reader reader(dir.path(), &pages);
            reader.openFiles({book, QUrl::fromLocalFile(broken.fileName()), QUrl::fromLocalFile(last)});
            QTRY_COMPARE(reader.property("tabs").toList().size(), 2);
            QTRY_VERIFY(!reader.busy);
            QCOMPARE(reader.book.value("path").toString(), last);
            QCOMPARE(reader.recent().size(), 2);
            QVERIFY(reader.error.contains("broken.djvu"));
        }
        QVERIFY(QFile::remove(last));
        Reader next(dir.path(), &pages);
        next.resume();
        QTRY_COMPARE(next.book.value("url").toUrl(), book);
        QCOMPARE(next.property("tabs").toList().size(), 1);
    }

    void clearHistoryRetainsActiveTabIdentity() {
        QTemporaryDir dir;
        Pages pages;
        Reader reader(dir.path(), &pages);
        reader.openPrivate(book);
        QTRY_VERIFY(!reader.busy);
        reader.save(2, 0, 2, 0);
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        reader.save(1, .2, 1.5, 0);
        const auto id = reader.book.value("tabId");
        QVERIFY(reader.clearHistory());
        QCOMPARE(reader.tabs().size(), 1);
        QCOMPARE(reader.activeTab, 0);
        QCOMPARE(reader.tabs().first().toMap().value("tabId"), id);
        reader.reload();
        QTRY_VERIFY(!reader.busy);
        QVERIFY(reader.privateBook);
        QCOMPARE(reader.book.value("tabId"), id);
        QCOMPARE(reader.book.value("page").toInt(), 1);
        QCOMPARE(reader.book.value("zoom").toDouble(), 1.5);
        QVERIFY(!reader.hasHistory());
    }

    void clearHistoryDuringBatch() {
        QTemporaryDir dir;
        Pages pages, otherPages;
        Reader reader(dir.path(), &pages);
        Reader other(dir.path(), &otherPages);
        connect(
            &reader, &Reader::changed, &other,
            [&] {
                QVERIFY(reader.busy);
                QVERIFY(other.clearHistory());
            },
            Qt::SingleShotConnection);
        reader.openFiles({book, single});
        QTRY_VERIFY(!reader.busy);
        QVERIFY(!other.hasHistory());
        QVERIFY(reader.recent().isEmpty());
        QVERIFY(reader.tabs().size() <= 1);
        QVERIFY(reader.book.value("url").toUrl() != single);
    }

    void privateAfterLibraryRestoresOrdinaryTabs() {
        QTemporaryDir dir;
        Pages pages;
        const auto path = dir.filePath("private.djvu");
        QVERIFY(QFile::copy(single.toLocalFile(), path));
        {
            Reader reader(dir.path(), &pages);
            reader.openFiles({book, single});
            QTRY_VERIFY(!reader.busy);
            reader.back();
            reader.openPrivate(QUrl::fromLocalFile(path));
            QTRY_VERIFY(!reader.busy);
            QVERIFY(reader.privateBook);
        }
        Reader next(dir.path(), &pages);
        next.resume();
        QTRY_VERIFY(!next.busy);
        QCOMPARE(next.tabs().size(), 2);
        QCOMPARE(next.activeTab, 1);
        QCOMPARE(next.tabs().first().toMap().value("path").toString(), book.toLocalFile());
        QCOMPARE(next.book.value("url").toUrl(), single);
        QVERIFY(!next.privateBook);
    }

    void closeSkipsUnavailableNeighbour() {
        QTemporaryDir dir;
        Pages pages;
        const auto path = dir.filePath("unavailable.djvu");
        QVERIFY(QFile::copy(single.toLocalFile(), path));
        Reader reader(dir.path(), &pages);
        reader.openFiles({book, QUrl::fromLocalFile(path), single});
        QTRY_VERIFY(!reader.busy);
        QVERIFY(QFile::remove(path));
        reader.closeTab(2);
        QTRY_VERIFY(!reader.busy);
        QCOMPARE(reader.book.value("url").toUrl(), book);
        QCOMPARE(reader.activeTab, 0);
        QCOMPARE(reader.tabs().size(), 2);
    }

    void privateOpening() {
        QTemporaryDir dir;
        Pages pages;
        {
            Reader reader(dir.path(), &pages);
            reader.openPrivate(single);
            QTRY_VERIFY(!reader.busy);
            QVERIFY(reader.privateBook);
            QCOMPARE(reader.book["title"].toString(), QString("single.djvu"));
            reader.saveDisplay({{"trim", true}});
            reader.save(0, .3, 2, .5);
            QVERIFY(!reader.hasHistory());
            QVERIFY(reader.recentPaths(5).isEmpty());
            QVERIFY(QDir(dir.path()).entryList({"*.png"}).isEmpty());
            QSettings settings(dir.filePath("session.ini"), QSettings::IniFormat);
            QVERIFY(!settings.contains("last"));
            QVERIFY(!settings.childGroups().contains("display"));
            QVERIFY(!settings.childGroups().contains("hash"));
            reader.open(book);
            QTRY_VERIFY(!reader.busy);
            QVERIFY(!reader.privateBook);
            reader.save(1, .2, 1, 0);
            reader.saveDisplay({{"trim", true}});
            reader.back();
            const auto prior = reader.recent();
            reader.hideSystemRecent(book.toLocalFile());
            reader.openPrivate(book);
            QTRY_VERIFY(!reader.busy);
            QCOMPARE(reader.book.value("page").toInt(), 1);
            reader.save(2, .5, 2, .3);
            reader.saveDisplay({{"trim", false}});
            reader.reload();
            QTRY_VERIFY(!reader.busy);
            QVERIFY(reader.privateBook);
            QCOMPARE(reader.book["page"].toInt(), 2);
            QCOMPARE(reader.book["zoom"].toDouble(), 2.);
            QCOMPARE(reader.recent(), prior);
            QVERIFY(reader.recentPaths(5).isEmpty());
        }
        Reader reader(dir.path(), &pages);
        reader.resume();
        QTRY_VERIFY(!reader.busy);
        QCOMPARE(reader.tabs().size(), 1);
        QCOMPARE(reader.book.value("url").toUrl(), book);
        QCOMPARE(reader.book["page"].toInt(), 1);
        QVERIFY(reader.book["display"].toMap()["trim"].toBool());
        QVERIFY(!reader.privateBook);
    }

    void privateWindowPreservesNormalSession() {
        QTemporaryDir dir;
        Pages pages, otherPages;
        const auto path = dir.filePath("missing.djvu");
        const auto url = QUrl::fromLocalFile(path);
        QVERIFY(QFile::copy(single.toLocalFile(), path));
        Reader normal(dir.path(), &pages);
        normal.open(url);
        QTRY_VERIFY(!normal.busy);
        normal.open(book);
        QTRY_VERIFY(!normal.busy);
        normal.save(1, .2, 1, 0);
        const auto original = normal.recent();
        QVERIFY(QFile::remove(path));
        {
            Reader other(dir.path(), &otherPages);
            other.openPrivate(url);
            QTRY_VERIFY(!other.busy);
            QVERIFY(!other.error.isEmpty());
            QCOMPARE(other.recent(), original);
            other.openPrivate(single);
            QTRY_VERIFY(!other.busy);
            QVERIFY(other.privateBook);
            other.back();
            QCOMPARE(other.recent(), original);
        }
        Reader restored(dir.path(), &otherPages);
        restored.resume();
        QTRY_VERIFY(!restored.busy);
        QCOMPARE(restored.book["url"].toUrl(), book);
        QCOMPARE(restored.book["page"].toInt(), 1);
        restored.openPrivate(single);
        QTRY_VERIFY(!restored.busy);
        QVERIFY(restored.privateBook);
        QVERIFY(!QSettings(dir.filePath("session.ini"), QSettings::IniFormat).contains("last"));
    }

    void replacementDuringLoad_data() {
        QTest::addColumn<bool>("reload");
        QTest::newRow("open") << false;
        QTest::newRow("reload") << true;
    }

    void replacementDuringLoad() {
        QFETCH(bool, reload);
        QTemporaryDir dir;
        Pages pages;
        const auto path = dir.filePath("twice.djvu");
        auto replace = [&](const QUrl &source) {
            QFile input(source.toLocalFile());
            QSaveFile output(path);
            return input.open(QIODevice::ReadOnly) && output.open(QIODevice::WriteOnly) &&
                   output.write(input.readAll()) == input.size() && output.commit();
        };
        QVERIFY(replace(book));
        Reader reader(dir.path(), &pages);
        reader.open(QUrl::fromLocalFile(path));
        QTRY_VERIFY(!reader.busy);
        QVERIFY(replace(single));
        QTRY_VERIFY(reader.fileChanged);
        connect(
            &reader, &Reader::replacingBook, &reader, [&] { QVERIFY(replace(book)); },
            Qt::SingleShotConnection);
        if (reload)
            reader.reload();
        else
            reader.open(QUrl::fromLocalFile(path));
        QTRY_VERIFY(!reader.busy);
        QCOMPARE(reader.book["total"].toInt(), 1);
        QTRY_VERIFY(reader.fileChanged);
        reader.reload();
        QTRY_VERIFY(!reader.busy);
        QCOMPARE(reader.book["total"].toInt(), 3);
        QVERIFY(!reader.fileChanged);
    }

    void reloadReplacedFile() {
        QTemporaryDir dir;
        Pages pages;
        const auto path = dir.filePath("replaced.djvu");
        QVERIFY(QFile::copy(book.toLocalFile(), path));
        Reader reader(dir.path(), &pages);
        reader.open(QUrl::fromLocalFile(path));
        QTRY_VERIFY(!reader.busy);
        reader.save(2, .375, 1.5, .25);
        reader.saveDisplay({{"trim", true}});
        reader.hideSystemRecent(path);
        QFile source(single.toLocalFile());
        QVERIFY(source.open(QIODevice::ReadOnly));
        QSaveFile replacement(path);
        QVERIFY(replacement.open(QIODevice::WriteOnly));
        QCOMPARE(replacement.write(source.readAll()), source.size());
        QVERIFY(replacement.commit());
        QTRY_VERIFY(reader.fileChanged);
        reader.reload();
        QTRY_VERIFY(!reader.busy);
        QVERIFY(reader.error.isEmpty());
        QVERIFY(!reader.fileChanged);
        QCOMPARE(reader.book["total"].toInt(), 1);
        QCOMPARE(reader.book["page"].toInt(), 0);
        QCOMPARE(reader.book["fraction"].toDouble(), .375);
        QCOMPARE(reader.book["zoom"].toDouble(), 1.5);
        QCOMPARE(reader.book["horizontal"].toDouble(), .25);
        QVERIFY(reader.book["display"].toMap()["trim"].toBool());
        QVERIFY(reader.recentPaths(5).isEmpty());
        const auto original = reader.book;
        const auto prior = reader.recent();
        QSaveFile invalid(path);
        QVERIFY(invalid.open(QIODevice::WriteOnly));
        QVERIFY(invalid.write("broken") > 0);
        QVERIFY(invalid.commit());
        QTRY_VERIFY(reader.fileChanged);
        reader.reload();
        QTRY_VERIFY(!reader.busy);
        QVERIFY(!reader.error.isEmpty());
        QCOMPARE(reader.book, original);
        QCOMPARE(reader.recent(), prior);
    }

    void clearWhileSwitchingBooks() {
        QTemporaryDir dir;
        Pages pages, secondPages;
        Reader first(dir.path(), &pages);
        Reader other(dir.path(), &secondPages);
        first.open(book);
        QTRY_VERIFY(!first.busy);
        connect(&first, &Reader::replacingBook, &other, [&] { QVERIFY(other.clearHistory()); });
        first.open(single);
        QTRY_VERIFY(!first.busy);
        QVERIFY(first.privateBook);
        QVERIFY(!other.hasHistory());
        other.resume();
        QVERIFY(!other.busy && other.book.isEmpty());
    }

    void forgottenBookCannotResume() {
        QTemporaryDir dir;
        Pages pages;
        QString cover;
        {
            Reader reader(dir.path(), &pages);
            reader.setStartInLibrary(true);
            reader.open(book);
            QTRY_VERIFY(!reader.busy);
            cover = reader.book["cover"].toUrl().toLocalFile();
        }
        QVERIFY(QFile::remove(cover));
        QVERIFY(QDir().mkdir(cover));
        {
            Reader library(dir.path(), &pages);
            library.resume();
            library.forget(book.toLocalFile());
            library.setStartInLibrary(false);
        }
        Reader next(dir.path(), &pages);
        next.resume();
        QVERIFY(!next.busy && next.recent().isEmpty());
        QVERIFY(next.hasHistory());
        QVERIFY(QDir().rmdir(cover));
        QVERIFY(QFile::copy(single.toLocalFile(), cover));
        QVERIFY(next.clearHistory());
        QVERIFY(!QFile::exists(cover));
        QVERIFY(!next.hasHistory());
    }

    void retryClearHistory() {
        QTemporaryDir dir;
        Pages pages;
        Reader reader(dir.path(), &pages);
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        const auto cover = reader.book["cover"].toUrl().toLocalFile();
        QVERIFY(QFile::remove(cover));
        QVERIFY(QDir().mkdir(cover));
        QVERIFY(!reader.clearHistory());
        QVERIFY(reader.hasHistory());
        QVERIFY(QDir().rmdir(cover));
        QVERIFY(reader.clearHistory());
        QVERIFY(!reader.hasHistory());
    }

    void revokeOtherWindow() {
        QTemporaryDir dir;
        Pages pages, otherPages;
        Reader first(dir.path(), &pages);
        Reader other(dir.path(), &otherPages);
        first.open(book);
        QTRY_VERIFY(!first.busy);
        first.save(1, .2, 1, 0);
        QVERIFY(other.clearHistory());
        first.saveDisplay({{"trim", true}});
        first.reload();
        QTRY_VERIFY(!first.busy);
        QVERIFY(first.privateBook);
        QVERIFY(!other.hasHistory());
        other.open(book);
        QTRY_VERIFY(!other.busy);
        QVERIFY(other.book["display"].toMap().isEmpty());
        first.save(2, 0, 1, 0);
        QCOMPARE(other.recent().first().toMap()["page"].toInt(), 0);
    }

    void systemVisibilityAndClear() {
        QTemporaryDir dir;
        Pages pages;
        Reader reader(dir.path(), &pages);
        reader.open(book);
        QTRY_VERIFY(!reader.busy);
        reader.saveDisplay({{"trim", true}});
        reader.open(single);
        QTRY_VERIFY(!reader.busy);
        QCOMPARE(reader.recent().size(), 2);
        QCOMPARE(reader.recentPaths(5).size(), 2);
        reader.setSystemRecentEnabled(false);
        QVERIFY(reader.recentPaths(5).isEmpty());
        QCOMPARE(reader.recent().size(), 2);
        reader.setSystemRecentEnabled(true);
        QCOMPARE(reader.recentPaths(5).size(), 2);
        reader.setSystemRecentEnabled(false);
        QVERIFY(reader.clearHistory());
        QVERIFY(reader.privateBook);
        const auto tabs = reader.property("tabs").toList();
        QCOMPARE(tabs.size(), 1);
        QVERIFY(tabs.first().toMap().value("privateBook").toBool());
        QVERIFY(!QSettings(dir.filePath("session.ini"), QSettings::IniFormat).contains("openTabs"));
        reader.saveDisplay({{"trim", true}});
        QVERIFY(reader.recent().isEmpty());
        QVERIFY(QDir(dir.path()).entryList({"*.png"}).isEmpty());
        QVERIFY(QFile::exists(single.toLocalFile()));
        QVERIFY(QFile::exists(book.toLocalFile()));
        Reader next(dir.path(), &pages);
        QVERIFY(!next.systemRecentEnabled);
        next.resume();
        QVERIFY(!next.busy && next.book.isEmpty());
        QVERIFY(!next.hasHistory());
        next.open(book);
        QTRY_VERIFY(!next.busy);
        QVERIFY(next.book["display"].toMap().isEmpty());
    }

    void restoreWaitsForSavedPage() {
        QTemporaryDir dir;
        Pages pages;
        {
            Reader reader(dir.path(), &pages);
            reader.open(book);
            QTRY_VERIFY(!reader.busy);
            reader.save(2, 0, 1, 0);
        }
        QSettings settings(dir.filePath("session.ini"), QSettings::IniFormat);
        {
            Reader reader(dir.path(), &pages);
            reader.resume();
            QTRY_VERIFY(!reader.busy);
            const auto serial = reader.book["serial"].toString();
            QVERIFY(!pages.requestImage(serial + "/0", nullptr, {100, 0}).isNull());
            QTest::qWait(5500);
            QVERIFY(!settings.contains("last"));
            QVERIFY(!pages.requestImage(serial + "/2", nullptr, {100, 0}).isNull());
            QTRY_COMPARE_WITH_TIMEOUT(settings.value("last").toString(), book.toLocalFile(), 7000);
        }
        {
            Reader reader(dir.path(), &pages);
            reader.resume();
            QTRY_VERIFY(!reader.busy);
            QVERIFY(!settings.contains("last"));
        }
        // A clean exit before the first image was requested is safe to resume.
        QCOMPARE(settings.value("last").toString(), book.toLocalFile());
    }

    void recoveryAndReload() {
        QTemporaryDir dir;
        Pages pages;
        {
            Reader reader(dir.path(), &pages);
            reader.open(book);
            QTRY_VERIFY(!reader.busy);
            reader.save(2, .5, 2., .25);
        }
        Reader reader(dir.path(), &pages);
        reader.resume();
        QVERIFY(reader.busy);
        // Inspect the persisted state before the decoding callback has run.
        Pages otherPages;
        Reader next(dir.path(), &otherPages);
        next.resume();
        QVERIFY(!next.busy && next.book.isEmpty());
        QTRY_VERIFY(!reader.busy);
        QCOMPARE(reader.book["page"].toInt(), 2);
        const auto oldSerial = reader.book["serial"].toInt();
        reader.save(1, .125, 1.5, .25);
        reader.reload();
        QTRY_VERIFY(!reader.busy);
        QVERIFY(reader.book["serial"].toInt() > oldSerial);
        QCOMPARE(reader.book["page"].toInt(), 1);
        QCOMPARE(reader.book["fraction"].toDouble(), .125);
        QCOMPARE(reader.book["horizontal"].toDouble(), .25);
        QCOMPARE(reader.book["zoom"].toDouble(), 1.5);
    }

    void migrationSnapshot() {
        QTemporaryDir dir;
        Pages pages;
        const auto database = dir.filePath("books.sqlite");
        const auto snapshot = dir.filePath("books.before-v1.sqlite");
        {
            Reader reader(dir.path(), &pages);
            QVERIFY(!QFile::exists(snapshot));
            reader.open(book);
            QTRY_VERIFY(!reader.busy);
            reader.save(1, .2, 1., 0.);
        }
        {
            auto db = QSqlDatabase::addDatabase("QSQLITE", "migration");
            db.setDatabaseName(database);
            QVERIFY(db.open());
            QSqlQuery query(db);
            QVERIFY(query.exec("DROP INDEX books_by_date"));
            QVERIFY(query.exec("PRAGMA user_version=0"));
        }
        QSqlDatabase::removeDatabase("migration");
        {
            Reader reader(dir.path(), &pages);
            QVERIFY2(reader.error.isEmpty(), qPrintable(reader.error));
            QVERIFY(QFile::exists(snapshot));
            reader.open(single);
            QTRY_VERIFY(!reader.busy);
            QCOMPARE(reader.recent().size(), 2);
        }
        QVERIFY(QFile::remove(database));
        QVERIFY(QFile::copy(snapshot, database));
        Reader restored(dir.path(), &pages);
        QCOMPARE(restored.recent().size(), 1);
        QCOMPARE(restored.recent().first().toMap()["page"].toInt(), 1);
        restored.forget(book.toLocalFile());
        QTRY_COMPARE_WITH_TIMEOUT(restored.pendingCount(), 0, 9000);
        QVERIFY(restored.recent().isEmpty());
        QVERIFY(restored.hasHistory());
        QVERIFY(restored.clearHistory());
        QVERIFY(!QFile::exists(snapshot));
        QVERIFY(!restored.hasHistory());
    }

    void systemRecents() {
        QTemporaryDir dir;
        Pages pages;
        QStringList paths;
        {
            Reader r(dir.path(), &pages);
            QVERIFY(r.recentPaths(5).isEmpty());
            for (int i = 0; i < 6; ++i) {
                const auto path = dir.filePath(QString("Книга & %1.djvu").arg(i));
                QVERIFY(QFile::copy(single.toLocalFile(), path));
                r.open(QUrl::fromLocalFile(path));
                QTRY_VERIFY(!r.busy);
                paths.prepend(path);
            }
            QCOMPARE(r.recentPaths(5), paths.mid(0, 5));
            r.hideSystemRecent(paths.first());
            QCOMPARE(r.recentPaths(5), paths.mid(1));
            QCOMPARE(r.recent().size(), 6);
        }
        Reader r(dir.path(), &pages);
        r.resume();
        QTRY_VERIFY(!r.busy);
        QCOMPARE(r.book.value("path").toString(), paths.first());
        QCOMPARE(r.recentPaths(5), paths.mid(1));
        r.back();
        Pages otherPages;
        Reader other(dir.path(), &otherPages);
        r.forget(paths.at(1));
        QCOMPARE(r.recentPaths(5), paths.mid(2));
        QCOMPARE(other.recentPaths(5), paths.mid(2));
        other.forget(paths.at(1));
        r.undoForget();
        QCOMPARE(r.recentPaths(5), paths.mid(2));
        other.undoForget();
        QCOMPARE(r.recentPaths(5), paths.mid(1));
        QCOMPARE(other.recentPaths(5), paths.mid(1));
        r.open(QUrl::fromLocalFile(paths.first()));
        QTRY_VERIFY(!r.busy);
        QCOMPARE(r.recentPaths(5), paths.mid(0, 5));
        r.back();
        // Simulate BeginList reporting the top book as removed during an explicit open.
        connect(&r, &Reader::changed, &r, [&] {
            if (r.busy)
                r.hideSystemRecent(paths.first());
        });
        r.open(QUrl::fromLocalFile(paths.first()));
        QTRY_VERIFY(!r.busy);
        QCOMPARE(other.recentPaths(5), paths.mid(0, 5));
    }
    void shorterReplacementClampsFinalSave() {
        QTemporaryDir dir;
        Pages pages;
        Reader reader(dir.path(), &pages);
        const auto path = dir.filePath("replaced.djvu");
        const auto url = QUrl::fromLocalFile(path);
        QVERIFY(QFile::copy(book.toLocalFile(), path));
        reader.open(url);
        QTRY_VERIFY(!reader.busy);
        QCOMPARE(reader.book["total"].toInt(), 3);
        connect(&reader, &Reader::replacingBook, &reader, [&reader] { reader.save(2, 0, 1, 0); });
        pages.setDocument({}); // Release the file handle before replacing the fixture on Windows.
        QVERIFY(QFile::remove(path));
        QVERIFY(QFile::copy(single.toLocalFile(), path));
        reader.open(url);
        QTRY_VERIFY(!reader.busy);
        QCOMPARE(reader.book["total"].toInt(), 1);
        QCOMPARE(reader.book["page"].toInt(), 0);
        QCOMPARE(reader.recent().first().toMap()["page"].toInt(), 0);
    }
    void failedSwitchKeepsSession() {
        QTemporaryDir dir;
        Pages pages;
        {
            Reader reader(dir.path(), &pages);
            reader.open(book);
            QTRY_VERIFY(!reader.busy);
            const auto prior = reader.book;
            QVERIFY(!prior.isEmpty());
            reader.save(1, .2, 1, 0);
            reader.open(QUrl::fromLocalFile(dir.filePath("missing.djvu")));
            QTRY_VERIFY(!reader.busy);
            QVERIFY(!reader.error.isEmpty());
            QCOMPARE(reader.book, prior);
        }
        Reader restored(dir.path(), &pages);
        restored.resume();
        QTRY_VERIFY(!restored.busy);
        QCOMPARE(restored.book["page"].toInt(), 1);
    }
    void restoreMovedBook() {
        QTemporaryDir dir;
        Pages pages;
        const auto old = dir.filePath("Книга 1.djvu");
        const auto moved = dir.filePath("Книга 2.djv");
        QVERIFY(QFile::copy(book.toLocalFile(), old));
        QVERIFY(QFile::copy(book.toLocalFile(), moved));
        {
            Reader r(dir.path(), &pages);
            r.open(QUrl::fromLocalFile(moved));
            QTRY_VERIFY(!r.busy);
            r.open(QUrl::fromLocalFile(old));
            QTRY_VERIFY(!r.busy);
            r.save(2, .3, 1.5, .4);
            r.saveDisplay({{"trim", true}});
            r.back();
            QVERIFY(QFile::remove(old));
            r.open(QUrl::fromLocalFile(old));
            QTRY_VERIFY(!r.busy);
            QVERIFY(r.error.isEmpty());
            const auto prior = r.recent();
            QCOMPARE(prior.size(), 2);
            r.relocate(single, old);
            QTRY_VERIFY(!r.busy);
            QVERIFY(!r.error.isEmpty());
            QCOMPARE(r.recent(), prior);
            r.open(QUrl::fromLocalFile(moved));
            QTRY_VERIFY(!r.busy);
            QSignalSpy switches(&r, &Reader::replacingBook);
            connect(&r, &Reader::replacingBook, &r, [&r](bool saveCurrent) {
                if (saveCurrent) {
                    r.save(0, 0, 1, 0);
                    r.saveDisplay({{"trim", false}});
                }
            });
            r.relocate(QUrl::fromLocalFile(moved), old);
            QTRY_VERIFY(!r.busy);
            QCOMPARE(r.recent().size(), 1);
            QCOMPARE(switches.count(), 1);
            QVERIFY(!switches.first().first().toBool());
            QCOMPARE(r.book.value("path").toString(), moved);
            QCOMPARE(r.book.value("fraction").toDouble(), .3);
            r.back();
            const auto before = r.recent();
            QCOMPARE(r.recentPaths(5), QStringList{moved});
            r.forget(moved);
            QVERIFY(r.recent().isEmpty());
            QVERIFY(r.recentPaths(5).isEmpty());
            r.undoForget();
            QCOMPARE(r.recentPaths(5), QStringList{moved});
            QCOMPARE(r.recent(), before);
        }
        Reader r(dir.path(), &pages);
        r.open(QUrl::fromLocalFile(moved));
        QTRY_VERIFY(!r.busy);
        QCOMPARE(r.book.value("page").toInt(), 2);
        QCOMPARE(r.book.value("zoom").toDouble(), 1.5);
        QVERIFY(r.book.value("display").toMap().value("trim").toBool());
        const auto cover = r.book.value("cover").toUrl().toLocalFile();
        r.back();
        r.forget(moved);
        QVERIFY(QFile::exists(cover));
        QTRY_COMPARE_WITH_TIMEOUT(r.pendingCount(), 0, 7500);
        QVERIFY(!QFile::exists(cover));
        QVERIFY(QFile::exists(moved));
        r.undoForget();
        QVERIFY(r.recent().isEmpty());
    }
    void independentRemovals() {
        QTemporaryDir dir;
        Pages pages;
        Reader r(dir.path(), &pages);
        const auto other = dir.filePath("copy.djvu");
        QVERIFY(QFile::copy(single.toLocalFile(), other));
        for (const auto &url : {book, single, QUrl::fromLocalFile(other)}) {
            r.open(url);
            QTRY_VERIFY(!r.busy);
            r.saveDisplay({{"trim", true}});
            r.back();
        }
        r.forget(single.toLocalFile());
        r.forget(other);
        r.relocate(single, book.toLocalFile());
        QTRY_VERIFY(!r.busy);
        QVERIFY(!r.error.isEmpty());
        QCOMPARE(r.pendingCount(), 2);
        r.open(single);
        QTRY_VERIFY(!r.busy);
        QVERIFY(r.book.value("display").toMap().isEmpty());
        QCOMPARE(r.pendingCount(), 1);
        r.back();
        r.undoForget();
        QCOMPARE(r.recent().size(), 3);
        r.open(QUrl::fromLocalFile(other));
        QTRY_VERIFY(!r.busy);
        QVERIFY(r.book.value("display").toMap().value("trim").toBool());
    }
    void reopenedInAnotherWindow() {
        QTemporaryDir dir;
        Pages pages, otherPages;
        Reader active(dir.path(), &pages);
        {
            Reader closing(dir.path(), &otherPages);
            closing.open(book);
            QTRY_VERIFY(!closing.busy);
            closing.back();
            closing.forget(book.toLocalFile());
            active.open(book);
            QTRY_VERIFY(!active.busy);
        }
        QCOMPARE(active.recent().size(), 1);
        QVERIFY(QFile::exists(active.book.value("cover").toUrl().toLocalFile()));
    }
    void unavailableFirstOpen() {
        QTemporaryDir dir;
        Pages p;
        Reader r(dir.path(), &p);
        r.open(QUrl::fromLocalFile(dir.filePath("Нет книги.djvu")));
        QTRY_VERIFY(!r.busy);
        QVERIFY(r.error.contains("Нет книги.djvu"));
        QFile invalid(dir.filePath("Ошибка.djvu"));
        QVERIFY(invalid.open(QIODevice::WriteOnly));
        invalid.write("invalid");
        invalid.close();
        r.open(QUrl::fromLocalFile(invalid.fileName()));
        QTRY_VERIFY(!r.busy);
        QVERIFY(r.error.contains("Ошибка.djvu"));
        QVERIFY(r.recent().isEmpty());
    }
    void missing() {
        QTemporaryDir dir;
        Pages p;
        QString path = dir.filePath("Книга 1.djvu");
        QVERIFY(QFile::copy(book.toLocalFile(), path));
        {
            Reader r(dir.path(), &p);
            r.open(QUrl::fromLocalFile(path));
            QTRY_VERIFY(!r.busy);
            QCOMPARE(r.book["title"].toString(), QString("Книга 1.djvu"));
        }
        QVERIFY(QFile::remove(path));
        Reader r(dir.path(), &p);
        r.resume();
        QTRY_VERIFY(!r.busy);
        QVERIFY(r.error.isEmpty() && r.book.isEmpty());
        QVERIFY(r.recent().first().toMap().value("missing").toBool());
        QVERIFY(r.recentPaths(5).isEmpty());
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
