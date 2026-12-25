#include "reader.h"
#include <libdjvu/ddjvuapi.h>
#include <libdjvu/miniexp.h>

struct Document::Impl {
    QMutex mutex;
    ddjvu_context_t *ctx=ddjvu_context_create("DjVuReader");
    ddjvu_document_t *doc=nullptr;
    ~Impl(){
        if(doc) ddjvu_document_release(doc);
        if(ctx) ddjvu_context_release(ctx);
    }
    void drain(bool wait=true){
        if(wait) ddjvu_message_wait(ctx);
        while(ddjvu_message_peek(ctx)) ddjvu_message_pop(ctx);
    }
};

static void walk(miniexp_t items, const QHash<QString,int> &ids, Document &book,int depth=0){
    if(depth>64) return;
    for(;miniexp_consp(items);items=miniexp_cdr(items)){
        auto item=miniexp_car(items);
        if(!miniexp_consp(item)) continue;
        auto name=miniexp_car(item), target=miniexp_cadr(item);
        if(miniexp_stringp(name) && miniexp_stringp(target)){
            QString link=QString::fromUtf8(miniexp_to_str(target));
            if(link.startsWith('#')){
                auto key=QUrl::fromPercentEncoding(link.mid(1).toUtf8());
                int page=ids.value(key,key.toInt()-1);
                if(page>=0 && page<book.ratios.size())
                    book.outline.append(QVariantMap{{"title",QString::fromUtf8(miniexp_to_str(name)).trimmed()},
                                                    {"page",page},{"depth",depth}});
            }
        }
        walk(miniexp_cddr(item),ids,book,depth+1);
    }
}

std::shared_ptr<Document> Document::open(QUrl url,QString folder){
    auto b=std::make_shared<Document>();
    b->error="Файл недоступен. Выберите его заново.";
    QString path=url.toLocalFile();
#ifdef Q_OS_ANDROID
    // Keep an app-private copy across provider permission changes.
    if(url.scheme()=="content"){
        QFile source(url.toString());
        if(!source.open(QIODevice::ReadOnly)) return b;
        auto dir=folder+"/imports/"+QCryptographicHash::hash(url.toEncoded(),QCryptographicHash::Sha256).toHex();
        QDir().mkpath(dir);
        auto name=QFileInfo(source).fileName();
        if(name.isEmpty() || name=="." || name=="..") name="Document.djvu";
        path=dir+"/"+name;
        QSaveFile file(path);
        if(!file.open(QIODevice::WriteOnly)) return b;
        while(!source.atEnd()){
            auto chunk=source.read(1024*1024);
            if(chunk.isEmpty() || file.write(chunk)!=chunk.size()) return b;
        }
        if(!file.commit()) return b;
    }
#else
    Q_UNUSED(folder)
#endif
    QFile input(path);
    if(!QFileInfo(path).isFile() || !input.open(QIODevice::ReadOnly)) return b;
    b->path=QFileInfo(path).absoluteFilePath();
    b->title=QFileInfo(path).fileName();
    b->error="Не удалось прочитать DjVu. Проверьте формат и целостность файла.";
    if(!input.read(8).startsWith("AT&TFORM")) return b;
    b->data=std::make_shared<Impl>();
    auto &d=*b->data;
    if(!d.ctx) return b;
    auto doc=d.doc=ddjvu_document_create_by_filename_utf8(d.ctx,b->path.toUtf8(),0);
    if(!doc) return b;
    while(!ddjvu_document_decoding_done(doc)) d.drain();
    if(ddjvu_document_decoding_error(doc)) return b;
    int count=ddjvu_document_get_pagenum(doc);
    if(count<=0) return b;
    for(int i=0;i<count;i++){
        ddjvu_pageinfo_t info{};
        ddjvu_status_t status;
        while((status=ddjvu_document_get_pageinfo(doc,i,&info))<DDJVU_JOB_OK) d.drain();
        if(status!=DDJVU_JOB_OK || info.width<=0 || info.height<=0) return b;
        b->ratios.append(qBound(.05,double(info.height)/info.width,20.));
    }
    miniexp_t toc;
    while((toc=ddjvu_document_get_outline(doc))==miniexp_dummy) d.drain();
    if(miniexp_consp(toc)){
        QHash<QString,int> ids;
        for(int i=0;i<ddjvu_document_get_filenum(doc);i++){
            ddjvu_fileinfo_t f{};
            if(ddjvu_document_get_fileinfo(doc,i,&f)==DDJVU_JOB_OK && f.pageno>=0){
                if(f.id) ids.insert(QString::fromUtf8(f.id),f.pageno);
                if(f.name) ids.insert(QString::fromUtf8(f.name),f.pageno);
            }
        }
        walk(miniexp_cdr(toc),ids,*b);
    }
    b->cover=b->render(0,128);
    if(!b->cover.isNull()) b->error.clear();
    return b;
}

QImage Document::render(int index,int width){
    if(index<0 || index>=ratios.size()) return {};
    QMutexLocker lock(&data->mutex);
    auto page=ddjvu_page_create_by_pageno(data->doc,index);
    if(!page) return {};
    auto release=qScopeGuard([&]{ddjvu_page_release(page);data->drain(false);});
    while(!ddjvu_page_decoding_done(page)) data->drain();
    if(ddjvu_page_decoding_error(page)) return {};
    double ratio=ratios[index].toDouble();
    int w=qBound(1,width,qMin(4096,int(std::sqrt(9000000/ratio))));
    int h=qMax(1,qRound(w*ratio));
    QImage image(w,h,QImage::Format_RGB888);
    if(image.isNull()) return {};
    auto fmt=ddjvu_format_create(DDJVU_FORMAT_RGB24,0,nullptr);
    ddjvu_format_set_row_order(fmt,1);
    ddjvu_rect_t rect{0,0,unsigned(w),unsigned(h)};
    bool ok=ddjvu_page_render(page,DDJVU_RENDER_COLOR,&rect,&rect,fmt,
                              image.bytesPerLine(),reinterpret_cast<char*>(image.bits()));
    ddjvu_format_release(fmt);
    return ok?image:QImage{};
}
QImage Pages::requestImage(const QString &id,QSize *size,const QSize &requested){
    auto doc=std::atomic_load(&active);
    if(!doc) return {};
    auto result=doc->render(id.section('/',1,1).toInt(),requested.width());
    if(size) *size=result.size();
    return result;
}
