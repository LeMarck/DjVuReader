#include "reader.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QtConcurrent>

static QString displayKey(const QString &path){
    return "display/"+QCryptographicHash::hash(path.toUtf8(),QCryptographicHash::Sha256).toHex();
}

void Reader::saveDisplay(QVariantMap options){
    if(book.isEmpty()) return;
    auto key=displayKey(book["path"].toString());
    if(settings.value(key).toMap()!=options) settings.setValue(key,options);
}

Reader::Reader(QString folder, Pages *pages)
    : root(folder), provider(pages),
      db(QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString())),
      settings(root+"/session.ini",QSettings::IniFormat) {
    QDir().mkpath(root);
    const int legacy=settings.value("dark",false).toBool()?1:0;
    theme=qBound(0,settings.value("theme",legacy).toInt(),2);
    db.setDatabaseName(root+"/books.sqlite");
    if(!db.open()) error=db.lastError().text();
    else {
        QSqlQuery create(db);
        if(!create.exec("CREATE TABLE IF NOT EXISTS books (path TEXT PRIMARY KEY,title TEXT,total INTEGER,"
                        "page INTEGER DEFAULT 0,fraction REAL DEFAULT 0,zoom REAL DEFAULT 1,"
                        "horizontal REAL DEFAULT 0,stamp INTEGER,cover TEXT)"))
            error=create.lastError().text();
    }
}
Reader::~Reader(){
    auto name=db.connectionName();
    db={};
    QSqlDatabase::removeDatabase(name);
}
void Reader::setTheme(int value){
    if(value<0 || value>2 || theme==value) return;
    theme=value;
    settings.setValue("theme",value);
    emit themeChanged();
}
QVariantList Reader::recent() const {
    QVariantList list;
    QSqlQuery q(db);
    if(q.exec("SELECT * FROM books ORDER BY stamp DESC")){
        while(q.next()){
            QVariantMap row;
            for(auto key:{"path","title","total","page","fraction","zoom","horizontal","cover"})
                row[key]=q.value(key);
            row["url"]=QUrl::fromLocalFile(row["path"].toString());
            list.append(row);
        }
    }
    return list;
}
void Reader::resume(){
    auto path=settings.value("last").toString();
    if(!path.isEmpty()) open(QUrl::fromLocalFile(path));
}
void Reader::open(QUrl url){
    if(busy || !book.isEmpty()) return;
    busy=true;
    error.clear();
    emit changed();
    auto watcher=new QFutureWatcher<std::shared_ptr<Document>>(this);
    connect(watcher,&QFutureWatcherBase::finished,this,[this,watcher]{
        auto doc=watcher->result();
        watcher->deleteLater();
        busy=false;
        settings.remove("last");
        error=doc->error;
        if(error.isEmpty()){
            auto cover=root+"/"+QCryptographicHash::hash(doc->path.toUtf8(),QCryptographicHash::Sha256).toHex()+".png";
            doc->cover.save(cover);
            QSqlQuery q(db);
            q.prepare("INSERT INTO books(path,title,total,stamp,cover) VALUES(?,?,?,?,?) "
                      "ON CONFLICT(path) DO UPDATE SET stamp=excluded.stamp,total=excluded.total,"
                      "title=excluded.title,cover=excluded.cover,page=min(page,excluded.total-1)");
            q.addBindValue(doc->path);
            q.addBindValue(doc->title);
            q.addBindValue(doc->ratios.size());
            q.addBindValue(QDateTime::currentMSecsSinceEpoch());
            q.addBindValue(QUrl::fromLocalFile(cover).toString());
            if(!q.exec()) error=q.lastError().text();
            else {
                for(auto row:recent()){
                    if(row.toMap()["path"]!=doc->path) continue;
                    book=row.toMap();
                    book["outline"]=doc->outline;
                    book["ratios"]=doc->ratios;
                    doc->serial=++serial;
                    book["serial"]=serial;
                    book["display"]=settings.value(displayKey(doc->path)).toMap();
                    std::atomic_store(&provider->active,doc);
                    settings.setValue("last",doc->path);
                    break;
                }
            }
        }
        settings.sync();
        emit changed();
    });
    watcher->setFuture(QtConcurrent::run(Document::open,url));
}
void Reader::save(int page,double fraction,double zoom,double horizontal){
    if(book.isEmpty() || page<0 || page>=book["total"].toInt()) return;
    QSqlQuery q(db);
    q.prepare("UPDATE books SET page=?,fraction=?,zoom=?,horizontal=? WHERE path=?");
    q.addBindValue(page);
    q.addBindValue(qBound(0.,fraction,1.));
    q.addBindValue(qBound(1.,zoom,4.));
    q.addBindValue(qBound(0.,horizontal,1.));
    q.addBindValue(book["path"]);
    if(!q.exec()) qWarning()<<q.lastError();
}
void Reader::back(){
    settings.remove("last");
    settings.sync();
    book.clear();
    std::atomic_store(&provider->active,std::shared_ptr<Document>{});
    emit changed();
}
void Reader::forget(QString path){
    if(busy || !book.isEmpty()) return;
    QSqlQuery q(db);
    q.prepare("DELETE FROM books WHERE path=? RETURNING cover");
    q.addBindValue(path);
    if(q.exec() && q.next()){
        settings.remove(displayKey(path));
        QFile::remove(QUrl(q.value(0).toString()).toLocalFile());
        q.finish();
    }
    emit changed();
}
