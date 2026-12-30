#include "reader.h"
#include <QtTest>
#include <QQmlApplicationEngine>
#include <QQuickWindow>

class Tests : public QObject {
    Q_OBJECT
    QUrl book = QUrl::fromLocalFile(QFINDTESTDATA("book.djvu"));
    QUrl single = QUrl::fromLocalFile(QFINDTESTDATA("single.djvu"));
private slots:
    void properties() {
        QFile source(single.toLocalFile());
        QVERIFY(source.open(QIODevice::ReadOnly));
        QByteArray data = source.readAll();
        // Append uncompressed metadata and a four-byte text layer to the tiny fixture.
        QDataStream out(&data, QIODevice::Append);
        auto chunk = [&](const QByteArray &id, const QByteArray &payload) {
            out.writeRawData(id.constData(), 4);
            out << quint32(payload.size());
            out.writeRawData(payload.constData(), payload.size());
            if (payload.size() % 2)
                out << quint8(0);
        };
        chunk("ANTa", R"((metadata (Title "Example")))");
        chunk("TXTa", QByteArray::fromHex("000004") + "Book");
        QDataStream header(&data, QIODevice::ReadWrite);
        QVERIFY(header.device()->seek(8));
        header << quint32(data.size() - 12);
        QTemporaryDir dir;
        QFile file(dir.filePath("text.djvu"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(data), data.size());
        file.close();
        auto doc = Document::open(QUrl::fromLocalFile(file.fileName()));
        QVERIFY2(doc->error.isEmpty(), qPrintable(doc->error));
        auto details = doc->properties(0);
        QCOMPARE(details["fields"].toMap()["Title"].toString(), QStringLiteral("Example"));
        QCOMPARE(details["text"].toString(), QStringLiteral("Есть"));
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
        QVERIFY(!image("0/1/0").isNull());
        auto night = image("0/0/1");
        auto lighter = image("0/0/0/30/0");
        QVERIFY(lighter != normal);
        QVERIFY(image("0/0/0/0/-50") != normal);
        for (int y = 0; y < normal.height(); ++y) {
            QCOMPARE(qRed(normal.pixel(50, y)) + qRed(night.pixel(50, y)), 255);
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
