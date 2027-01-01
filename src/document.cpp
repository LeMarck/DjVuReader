#include "reader.h"
#include <QPolygonF>
#include <algorithm>
#include <cstdlib>
#include <libdjvu/ddjvuapi.h>
#include <libdjvu/miniexp.h>

struct Document::Impl {
    QMutex mutex;
    QHash<QString, int> ids;
    QList<int> rotations;
    ddjvu_context_t *ctx = ddjvu_context_create("DjVuReader");
    ddjvu_document_t *doc = nullptr;
    ~Impl() {
        if (doc)
            ddjvu_document_release(doc);
        if (ctx)
            ddjvu_context_release(ctx);
    }
    void drain(bool wait = true) {
        if (wait)
            ddjvu_message_wait(ctx);
        while (ddjvu_message_peek(ctx))
            ddjvu_message_pop(ctx);
    }
};

static QRectF rotated(QRectF rect, int turns) {
    for (int i = 0; i < (turns + 4) % 4; ++i)
        rect = QRectF(1 - rect.bottom(), rect.left(), rect.height(), rect.width());
    return rect;
}

static void walk(miniexp_t items, const QHash<QString, int> &ids, Document &book, int depth = 0,
                 int nesting = 0) {
    if (nesting > 64)
        return;
    for (; miniexp_consp(items); items = miniexp_cdr(items)) {
        auto item = miniexp_car(items);
        if (!miniexp_consp(item))
            continue;
        int childDepth = depth;
        auto name = miniexp_car(item), target = miniexp_cadr(item);
        if (miniexp_stringp(name) && miniexp_stringp(target)) {
            QString link = QString::fromUtf8(miniexp_to_str(target));
            if (link.startsWith('#')) {
                auto key = QUrl::fromPercentEncoding(link.mid(1).toUtf8());
                const int number = key.toInt();
                int page = ids.value(key, number > 0 ? number - 1 : -1);
                if (page >= 0 && page < book.ratios.size()) {
                    ++childDepth;
                    book.outline.append(
                        QVariantMap{{"title", QString::fromUtf8(miniexp_to_str(name)).trimmed()},
                                    {"page", page},
                                    {"depth", depth}});
                }
            }
        }
        walk(miniexp_cddr(item), ids, book, childDepth, nesting + 1);
    }
}

std::shared_ptr<Document> Document::open(const QUrl &url) {
    auto b = std::make_shared<Document>();
    b->error = QCoreApplication::translate("Reader", "Файл недоступен. Выберите его заново.");
    QString path = url.toLocalFile();
    QFile input(path);
    const QFileInfo source(path);
    if (!source.isFile() || !input.open(QIODevice::ReadOnly))
        return b;
    b->revision = DocumentWatch::Revision::read(source);
    b->path = source.absoluteFilePath();
    b->title = source.fileName();
    b->error = QCoreApplication::translate(
        "Reader", "Не удалось прочитать DjVu. Проверьте формат и целостность файла.");
    if (!input.read(8).startsWith("AT&TFORM"))
        return b;
    b->data = std::make_shared<Impl>();
    auto &d = *b->data;
    if (!d.ctx)
        return b;
    auto doc = d.doc = ddjvu_document_create_by_filename_utf8(d.ctx, b->path.toUtf8(), 0);
    if (!doc)
        return b;
    while (!ddjvu_document_decoding_done(doc))
        d.drain();
    if (ddjvu_document_decoding_error(doc))
        return b;
    int count = ddjvu_document_get_pagenum(doc);
    if (count <= 0)
        return b;
    for (int i = 0; i < count; i++) {
        ddjvu_pageinfo_t info{};
        ddjvu_status_t status;
        while ((status = ddjvu_document_get_pageinfo(doc, i, &info)) < DDJVU_JOB_OK)
            d.drain();
        if (status != DDJVU_JOB_OK || info.width <= 0 || info.height <= 0)
            return b;
        d.rotations.append(info.rotation);
        b->scans.append(QVariantMap{{"width", info.width}, {"height", info.height}, {"dpi", info.dpi}});
        b->ratios.append(qBound(.05, double(info.height) / info.width, 20.));
    }
    miniexp_t toc;
    while ((toc = ddjvu_document_get_outline(doc)) == miniexp_dummy)
        d.drain();
    b->labels.resize(count);
    for (int i = 0; i < ddjvu_document_get_filenum(doc); i++) {
        ddjvu_fileinfo_t f{};
        if (ddjvu_document_get_fileinfo(doc, i, &f) != DDJVU_JOB_OK || f.pageno < 0 || f.pageno >= count)
            continue;
        const auto id = QString::fromUtf8(f.id);
        const auto name = QString::fromUtf8(f.name);
        const auto title = QString::fromUtf8(f.title).simplified();
        if (!id.isEmpty())
            d.ids.insert(id, f.pageno);
        if (!name.isEmpty())
            d.ids.insert(name, f.pageno);
        // DjVuLibre falls back to the file name when there is no explicit title.
        if (title != name && title != id && title != QString::number(f.pageno + 1))
            b->labels[f.pageno] = title;
    }
    if (miniexp_consp(toc)) {
        walk(miniexp_cdr(toc), d.ids, *b);
        ddjvu_miniexp_release(doc, toc);
    }
    b->cover = b->render(0, 128);
    if (!b->cover.isNull()) {
        b->error.clear();
        QCryptographicHash hash(QCryptographicHash::Sha256);
        if (input.seek(0) && hash.addData(&input))
            b->fingerprint = hash.result();
    }
    return b;
}

QVariantMap Document::properties(int page) {
    if (page < 0 || page >= scans.size())
        return {};
    QMutexLocker lock(&data->mutex);
    auto doc = data->doc;
    auto result = scans.at(page).toMap();
    result["size"] =
        QLocale(QCoreApplication::translate("Reader", "ru_RU")).formattedDataSize(QFileInfo(path).size());
    QVariantMap fields;
    auto collect = [&](miniexp_t anno) {
        if (!miniexp_consp(anno))
            return;
        auto keys = ddjvu_anno_get_metadata_keys(anno);
        for (auto key = keys; key && *key; ++key) {
            auto value = ddjvu_anno_get_metadata(anno, *key);
            if (value)
                fields[QString::fromUtf8(miniexp_to_name(*key))] = QString::fromUtf8(value);
        }
        std::free(static_cast<void *>(keys));
        ddjvu_miniexp_release(doc, anno);
    };
    miniexp_t expr;
    while ((expr = ddjvu_document_get_anno(doc, 1)) == miniexp_dummy)
        data->drain();
    collect(expr);
    while ((expr = ddjvu_document_get_pageanno(doc, page)) == miniexp_dummy)
        data->drain();
    collect(expr);
    result["fields"] = fields;
    while ((expr = ddjvu_document_get_pagetext(doc, page, "page")) == miniexp_dummy)
        data->drain();
    result["text"] = miniexp_consp(expr)   ? QCoreApplication::translate("Reader", "Есть")
                     : expr == miniexp_nil ? QCoreApplication::translate("Reader", "Нет")
                                           : QCoreApplication::translate("Reader", "Неизвестно");
    if (miniexp_consp(expr))
        ddjvu_miniexp_release(doc, expr);
    return result;
}

namespace {
QVariantMap geometry(const QRectF &rect) {
    return {{"x", rect.x()}, {"y", rect.y()}, {"width", rect.width()}, {"height", rect.height()}};
}

// DjVu uses a bottom-left origin. Text zones supply opposite corners, map areas supply sizes.
QRectF readRect(miniexp_t node, QSize size, bool area) {
    double values[4]{};
    for (int i = 0; i < 4; ++i) {
        auto n = miniexp_nth(i + 1, node);
        if (!miniexp_numberp(n))
            return {};
        values[i] = miniexp_to_int(n);
    }
    const auto [x, y, a, b] = values;
    const auto w = area ? a : a - x;
    const auto h = area ? b : b - y;
    if (w <= 0 || h <= 0)
        return {};
    return QRectF(x / size.width(), 1 - (y + h) / size.height(), w / size.width(), h / size.height())
        .intersected(QRectF(0, 0, 1, 1));
}

struct PageText {
    struct Zone {
        qsizetype start, end;
        QRectF rect;
    };
    QString text;
    QList<Zone> zones;

    bool read(miniexp_t node, QSize size, int rotation, int depth = 0) {
        if (depth > 12)
            return false;
        const QRectF rect = rotated(readRect(node, size, false), -rotation);
        auto rest = node;
        // Skip the zone type and its four coordinates.
        for (int i = 0; i < 5; ++i)
            rest = miniexp_cdr(rest);
        for (; miniexp_consp(rest); rest = miniexp_cdr(rest)) {
            const auto part = miniexp_car(rest);
            if (miniexp_consp(part)) {
                if (!read(part, size, rotation, depth + 1))
                    return false;
            } else if (miniexp_stringp(part)) {
                const auto word = QString::fromUtf8(miniexp_to_str(part)).simplified();
                if (word.isEmpty())
                    continue;
                if (zones.size() >= 100000 || text.size() + word.size() > 2000000)
                    return false;
                if (!text.isEmpty())
                    text += ' ';
                const auto start = text.size();
                text += word;
                // A page-only OCR zone has no useful location for a match.
                zones.append({start, text.size(), depth == 0 ? QRectF{} : rect});
            }
        }
        return true;
    }

    bool wordCharacter(qsizetype pos) const {
        if (pos < 0 || pos >= text.size())
            return false;
        auto ch = text.at(pos);
        return ch.isLetterOrNumber() || ch.isMark() || ch == '_';
    }
};
} // namespace

Document::SearchResult Document::search(const QString &term, bool matchCase, bool whole,
                                        const std::atomic_bool &cancelled) {
    SearchResult result{"noText", {}};
    if (term.isEmpty() || term.size() > 2048)
        return {"error", {}};
    qsizetype rectBudget = 20000;
    for (int page = 0; page < scans.size() && !cancelled; ++page) {
        PageText content;
        {
            // Release the decoder between pages so rendering and annotation requests can interleave.
            QMutexLocker lock(&data->mutex);
            if (cancelled)
                break;
            miniexp_t expr;
            while ((expr = ddjvu_document_get_pagetext(data->doc, page, "word")) == miniexp_dummy)
                data->drain();
            if (expr == miniexp_nil)
                continue;
            if (!miniexp_consp(expr))
                return {"error", {}};
            auto release = qScopeGuard([&] { ddjvu_miniexp_release(data->doc, expr); });
            const auto scan = scans.at(page).toMap();
            QSize size(scan.value("width").toInt(), scan.value("height").toInt());
            const int rotation = data->rotations.at(page);
            if (rotation % 2)
                size.transpose();
            if (!content.read(expr, size, rotation))
                return {"error", {}};
        }
        const auto &text = content.text;
        if (text.isEmpty())
            continue;
        result.state = "ready";
        qsizetype zone = 0;
        for (qsizetype from = 0; !cancelled;) {
            const auto start = text.indexOf(term, from, matchCase ? Qt::CaseSensitive : Qt::CaseInsensitive);
            if (start < 0)
                break;
            const auto end = start + term.size();
            if (whole && (content.wordCharacter(start - 1) || content.wordCharacter(end))) {
                from = start + 1;
                continue;
            }
            if (result.matches.size() >= 5000) {
                result.limited = true;
                return result;
            }
            from = end;
            QVariantList rects;
            while (zone < content.zones.size() && content.zones.at(zone).end <= start)
                ++zone;
            for (auto i = zone; i < content.zones.size() && content.zones.at(i).start < end; ++i) {
                auto rect = content.zones.at(i).rect;
                if (rect.isEmpty())
                    continue;
                if (--rectBudget < 0) {
                    result.limited = true;
                    return result;
                }
                rects.append(geometry(rect));
            }
            const auto prefix = qMin<qsizetype>(start, 42);
            result.matches.append(QVariantMap{{"page", page},
                                              {"before", text.mid(start - prefix, prefix)},
                                              {"text", text.mid(start, term.size())},
                                              {"after", text.mid(end, 42)},
                                              {"rects", rects}});
        }
    }
    return result;
}

static QVariantMap linkGeometry(miniexp_t shape, QSize size, int &pointBudget) {
    if (!miniexp_consp(shape))
        return {};
    const auto kind = miniexp_car(shape);
    if (kind == miniexp_symbol("rect") || kind == miniexp_symbol("oval")) {
        const auto rect = readRect(shape, size, true);
        if (rect.isEmpty())
            return {};
        auto map = geometry(rect);
        if (kind == miniexp_symbol("oval"))
            map["shape"] = "oval";
        return map;
    }
    if (kind != miniexp_symbol("poly"))
        return {};
    QPolygonF polygon;
    for (auto rest = miniexp_cdr(shape); rest; rest = miniexp_cddr(rest)) {
        if (polygon.size() >= 1024 || pointBudget <= 0 || !miniexp_consp(rest))
            return {};
        const auto x = miniexp_car(rest);
        const auto y = miniexp_cadr(rest);
        if (!miniexp_numberp(x) || !miniexp_numberp(y))
            return {};
        --pointBudget;
        polygon.append(
            QPointF(double(miniexp_to_int(x)) / size.width(), 1 - double(miniexp_to_int(y)) / size.height()));
    }
    const auto bounds = polygon.boundingRect().intersected(QRectF(0, 0, 1, 1));
    if (polygon.size() < 3 || bounds.isEmpty())
        return {};
    QVariantList points;
    for (const auto &point : std::as_const(polygon))
        points.append(QVariantMap{{"x", point.x()}, {"y", point.y()}});
    auto map = geometry(bounds);
    map["shape"] = "poly";
    map["points"] = points;
    return map;
}

QVariantList Document::links(int page) {
    if (page < 0 || page >= scans.size())
        return {};
    QMutexLocker lock(&data->mutex);
    miniexp_t anno;
    while ((anno = ddjvu_document_get_pageanno(data->doc, page)) == miniexp_dummy)
        data->drain();
    if (!miniexp_consp(anno))
        return {};
    auto areas = ddjvu_anno_get_hyperlinks(anno);
    auto release = qScopeGuard([&] {
        std::free(static_cast<void *>(areas));
        ddjvu_miniexp_release(data->doc, anno);
    });
    const auto scan = scans.at(page).toMap();
    const QSize size(scan.value("width").toInt(), scan.value("height").toInt());
    QVariantList links;
    int pointBudget = 16384;
    for (int i = 0; areas && areas[i] && links.size() < 1024; ++i) {
        auto dest = miniexp_cadr(areas[i]);
        if (miniexp_consp(dest) && miniexp_car(dest) == miniexp_symbol("url"))
            dest = miniexp_cadr(dest);
        if (!miniexp_stringp(dest))
            continue;
        const auto url = QByteArray(miniexp_to_str(dest));
        if (!url.startsWith('#'))
            continue;
        const auto key = QUrl::fromPercentEncoding(url.mid(1));
        bool ok = false;
        const qint64 number = key.toInt(&ok);
        qint64 target = data->ids.value(key, -1);
        if (target < 0 && ok) {
            const bool relative = key.startsWith('+') || key.startsWith('-');
            target = relative ? page + number : number - 1;
        }
        if (target < 0 || target >= scans.size())
            continue;
        auto map = linkGeometry(miniexp_nth(3, areas[i]), size, pointBudget);
        if (map.isEmpty())
            continue;
        map["target"] = int(target);
        links.append(map);
    }
    return links;
}

QImage Document::render(int index, int width, int layer, bool *fallback) {
    if (fallback)
        *fallback = false;
    if (index < 0 || index >= ratios.size())
        return {};
    QMutexLocker lock(&data->mutex);
    auto page = ddjvu_page_create_by_pageno(data->doc, index);
    if (!page)
        return {};
    auto release = qScopeGuard([&] {
        ddjvu_page_release(page);
        data->drain(false);
    });
    while (!ddjvu_page_decoding_done(page))
        data->drain();
    if (ddjvu_page_decoding_error(page))
        return {};
    double ratio = ratios.at(index).toDouble();
    int w = qBound(1, width, qMin(4096, int(std::sqrt(9000000 / ratio))));
    int h = qMax(1, qRound(w * ratio));
    QImage image(w, h, QImage::Format_RGB888);
    if (image.isNull())
        return {};
    auto fmt = ddjvu_format_create(DDJVU_FORMAT_RGB24, 0, nullptr);
    ddjvu_format_set_row_order(fmt, 1);
    ddjvu_rect_t rect{0, 0, unsigned(w), unsigned(h)};
    // MASKONLY reports missing masks instead of silently returning a colour pixmap.
    constexpr ddjvu_render_mode_t modes[] = {DDJVU_RENDER_COLOR, DDJVU_RENDER_MASKONLY,
                                             DDJVU_RENDER_FOREGROUND, DDJVU_RENDER_BACKGROUND};
    auto draw = [&](ddjvu_render_mode_t mode) {
        return ddjvu_page_render(page, mode, &rect, &rect, fmt, image.bytesPerLine(),
                                 reinterpret_cast<char *>(image.bits()));
    };
    if (layer < 0 || layer >= int(std::size(modes)))
        layer = 0;
    bool ok = draw(modes[layer]);
    if (!ok && layer) {
        ok = draw(DDJVU_RENDER_COLOR);
        if (fallback)
            *fallback = ok;
    }
    ddjvu_format_release(fmt);
    return ok ? image : QImage{};
}

// Keep the page aspect ratio so trimming cannot move the reading position.
static QImage trimPaper(const QImage &image, QRectF &crop) {
    const int w = image.width(), h = image.height();
    int left = w, top = h, right = -1, bottom = -1;
    for (int y = 0; y < h; ++y) {
        auto row = image.constScanLine(y);
        for (int x = 0; x < w; ++x) {
            auto p = row + qsizetype(3) * x;
            if (qGray(p[0], p[1], p[2]) >= 220)
                continue;
            left = qMin(left, x);
            right = qMax(right, x);
            top = qMin(top, y);
            bottom = y;
        }
    }
    if (right < left)
        return image;
    const double scale =
        qBound(.55, qMax(double(right - left + 1) / w, double(bottom - top + 1) / h) + .04, 1.);
    const int cw = qCeil(scale * w), ch = qCeil(scale * h);
    const int x = qBound(0, (left + right + 1 - cw) / 2, w - cw);
    const int y = qBound(0, (top + bottom + 1 - ch) / 2, h - ch);
    crop = QRectF(double(x) / w, double(y) / h, double(cw) / w, double(ch) / h);
    return image.copy(x, y, cw, ch);
}

static void tone(QImage &image, int mode, int brightness, int contrast, int gamma, int temperature) {
    if (!mode && !brightness && !contrast && gamma == 100 && !temperature)
        return;
    // Build the three transfer curves once per page. Neutral settings keep the old integer mapping.
    uchar levels[3][256];
    for (int i = 0; i < 256; ++i) {
        int adjusted = gamma == 100 ? i : qRound(255 * std::pow(i / 255., 100. / gamma));
        int value = qBound(0, 128 + (adjusted - 128) * (100 + contrast) / 100 + brightness * 255 / 100, 255);
        levels[0][i] = qRound(value * (1. + qMin(0, temperature) * .003));
        levels[1][i] = qRound(value * (1. - std::abs(temperature) * .001));
        levels[2][i] = qRound(value * (1. - qMax(0, temperature) * .003));
    }
    for (int y = 0; y < image.height(); ++y) {
        auto p = image.scanLine(y);
        for (int x = 0; x < image.width(); ++x, p += 3) {
            if (mode == 1) {
                // Invert neutral paper and ink. Blend smoothly into the original
                // colours of illustrations as the RGB channel spread increases.
                const int chroma = std::max({p[0], p[1], p[2]}) - std::min({p[0], p[1], p[2]});
                const int keep = qBound(0, chroma - 16, 48);
                const int ink = 205 * (255 - qGray(p[0], p[1], p[2])) / 255;
                constexpr int paper[] = {27, 34, 38};
                for (int c = 0; c < 3; ++c)
                    p[c] = ((paper[c] + ink) * (48 - keep) + p[c] * keep + 24) / 48;
            }
            for (int c = 0; c < 3; ++c)
                p[c] = levels[c][p[c]];
        }
    }
}

QImage Pages::requestImage(const QString &id, QSize *size, const QSize &requested) {
    std::shared_ptr<Document> doc;
    {
        QMutexLocker lock(&mutex);
        doc = active;
    }
    // serial/page/quarter-turns/trim/palette/brightness/contrast/layer/gamma/temperature
    const auto parts = id.split('/');
    if (!doc || parts.value(0).toInt() != doc->serial)
        return {};
    int page = parts.value(1).toInt(), turns = parts.value(2).toInt() % 4;
    if (page < 0 || page >= doc->ratios.size())
        return {};
    bool trim = parts.value(3) == "1";
    double width = requested.width() * (trim ? 1.35 : 1.);
    if (turns % 2)
        width /= doc->ratios.at(page).toDouble();
    const int layer = parts.value(7).toInt();
    bool fallback = false;
    auto result = doc->render(page, qCeil(qMin(width, 4096.)), layer, &fallback);
    if (fallback)
        emit layerMissing(doc->serial, page, layer);
    if (result.isNull())
        return {};
    if (trim) {
        QRectF crop(0, 0, 1, 1);
        result = trimPaper(result, crop);
        emit cropReady(doc->serial, page, turns, layer, rotated(crop, turns));
    }
    tone(result, parts.value(4).toInt(), qBound(-50, parts.value(5).toInt(), 50),
         qBound(-75, parts.value(6).toInt(), 100), qBound(50, parts.value(8, "100").toInt(), 150),
         qBound(-100, parts.value(9).toInt(), 100));
    if (turns)
        result = result.transformed(QTransform().rotate(90 * turns));
    if (size)
        *size = result.size();
    if (!result.isNull())
        emit rendered(doc->serial, page);
    return result;
}
