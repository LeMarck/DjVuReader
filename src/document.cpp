#include "reader.h"
#include <algorithm>
#include <cstdlib>
#include <libdjvu/ddjvuapi.h>
#include <libdjvu/miniexp.h>

struct Document::Impl {
    QMutex mutex;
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
                int page = ids.value(key, key.toInt() - 1);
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
        b->scans.append(QVariantMap{{"width", info.width}, {"height", info.height}, {"dpi", info.dpi}});
        b->ratios.append(qBound(.05, double(info.height) / info.width, 20.));
    }
    miniexp_t toc;
    while ((toc = ddjvu_document_get_outline(doc)) == miniexp_dummy)
        d.drain();
    if (miniexp_consp(toc)) {
        QHash<QString, int> ids;
        for (int i = 0; i < ddjvu_document_get_filenum(doc); i++) {
            ddjvu_fileinfo_t f{};
            if (ddjvu_document_get_fileinfo(doc, i, &f) == DDJVU_JOB_OK && f.pageno >= 0) {
                if (f.id)
                    ids.insert(QString::fromUtf8(f.id), f.pageno);
                if (f.name)
                    ids.insert(QString::fromUtf8(f.name), f.pageno);
            }
        }
        walk(miniexp_cdr(toc), ids, *b);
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
    double ratio = ratios[index].toDouble();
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
static QImage trimPaper(const QImage &image) {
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
    return image.copy(qBound(0, (left + right + 1 - cw) / 2, w - cw),
                      qBound(0, (top + bottom + 1 - ch) / 2, h - ch), cw, ch);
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
        width /= doc->ratios[page].toDouble();
    const int layer = parts.value(7).toInt();
    bool fallback = false;
    auto result = doc->render(page, qCeil(qMin(width, 4096.)), layer, &fallback);
    if (fallback)
        emit layerMissing(doc->serial, page, layer);
    if (result.isNull())
        return {};
    if (trim)
        result = trimPaper(result);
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
