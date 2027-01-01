#pragma once
#include <QDataStream>
#include <QFile>

// Use single.djvu as the 100 x 150 source page.
inline bool writeTextFixture(const QString &sourcePath, const QString &destPath, bool wordZones = true) {
    QFile source(sourcePath);
    if (!source.open(QIODevice::ReadOnly))
        return false;
    QByteArray data = source.readAll();
    // Append metadata, link annotations and an uncompressed text layer.
    QDataStream out(&data, QIODevice::Append);
    auto chunk = [&](const QByteArray &id, const QByteArray &payload) {
        out.writeRawData(id.constData(), 4);
        out << quint32(payload.size());
        out.writeRawData(payload.constData(), payload.size());
        if (payload.size() % 2)
            out << quint8(0);
    };
    chunk("ANTa", R"((metadata (Title "Example")))"
                  "(maparea (url \"#1\" \"_self\") \"\" (rect 10 30 20 60))"
                  "(maparea \"#1\" \"\" (oval 40 30 20 60))"
                  "(maparea \"#1\" \"\" (poly 70 30 90 30 80 90))"
                  "(maparea \"#1\" \"\" (poly 70 30 90 30 80))"
                  "(maparea \"mailto:sample@example.org\" \"\" (rect 0 0 45 45))"
                  "(maparea \"#2\" \"\" (rect 0 0 45 45))");
    const auto text = QStringLiteral("Кот кот котёнок. Белый кот.").toUtf8();
    QByteArray payload;
    QDataStream layer(&payload, QIODevice::Append);
    auto count = [&](qsizetype n) { layer << quint8(n >> 16) << quint16(n); };
    count(text.size());
    layer.writeRawData(text.constData(), text.size());
    layer << quint8(1); // Zone version.
    auto zone = [&](int type, int x, int y, int w, int h, qsizetype length, int children) {
        layer << quint8(type) << quint16(x + 32768) << quint16(y + 32768) << quint16(w + 32768)
              << quint16(h + 32768) << quint16(32768);
        count(length);
        count(children);
    };
    zone(1, 0, 0, 100, 150, text.size(), wordZones ? 5 : 0);
    auto words = text.split(' ');
    for (int i = 0; wordZones && i < words.size(); ++i)
        zone(6, i ? 2 : 10, i ? 0 : 30, 14, 15, words.at(i).size() + (i < 4), 0);
    chunk("TXTa", payload);
    QDataStream header(&data, QIODevice::ReadWrite);
    if (!header.device()->seek(8))
        return false;
    header << quint32(data.size() - 12);
    QFile file(destPath);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.flush();
}
