#include "reader.h"
#include <QtTest>
#include <QQmlApplicationEngine>
#include <QQuickWindow>

class Tests : public QObject {
    Q_OBJECT
    QUrl book = QUrl::fromLocalFile(QFINDTESTDATA("book.djvu"));
    QUrl single = QUrl::fromLocalFile(QFINDTESTDATA("single.djvu"));
private slots:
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
        QSettings(dir.filePath("session.ini"), QSettings::IniFormat).remove("language");
        Reader upgraded(dir.path(), &pages);
        QCOMPARE(upgraded.language, 1);
        QVERIFY(!upgraded.english());
        upgraded.resume();
        QTRY_VERIFY(!upgraded.busy);
        QCOMPARE(upgraded.book["page"].toInt(), 1);
    }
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
