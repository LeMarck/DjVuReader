#pragma once
#include <QtCore>
#include <QQuickImageProvider>
#include <QSqlDatabase>

struct Document {
    struct Impl;
    std::shared_ptr<Impl> data;
    QString path, title, error;
    QVariantList ratios, outline;
    QImage cover;
    int serial=0;
    static std::shared_ptr<Document> open(QUrl url);
    QImage render(int page, int width);
};

class Pages : public QQuickImageProvider {
public:
    Pages() : QQuickImageProvider(Image, ForceAsynchronousImageLoading) {}
    void setDocument(std::shared_ptr<Document> doc){
        QMutexLocker lock(&mutex);
        active.swap(doc);
    }
    QImage requestImage(const QString &, QSize *, const QSize &) override;
private:
    QMutex mutex;
    std::shared_ptr<Document> active;
};

class Reader : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList recent READ recent NOTIFY changed)
    Q_PROPERTY(QVariantMap book MEMBER book NOTIFY changed)
    Q_PROPERTY(bool busy MEMBER busy NOTIFY changed)
    Q_PROPERTY(QString error MEMBER error NOTIFY changed)
    Q_PROPERTY(int theme MEMBER theme WRITE setTheme NOTIFY themeChanged)
public:
    Reader(QString folder, Pages *pages);
    ~Reader();
    QVariantList recent() const;
    QVariantMap book;
    QString error;
    bool busy=false;
    int theme=0;
    void setTheme(int value);
    Q_INVOKABLE void resume();
    Q_INVOKABLE void open(QUrl url);
    Q_INVOKABLE void save(int page,double fraction,double zoom,double horizontal);
    Q_INVOKABLE void saveDisplay(QVariantMap options);
    Q_INVOKABLE void back();
    Q_INVOKABLE void forget(QString path);
signals:
    void changed();
    void themeChanged();
private:
    QString root;
    Pages *provider;
    QSqlDatabase db;
    QSettings settings;
    int serial=0;
};
