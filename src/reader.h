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
    QVariantList scans;
    QVariantMap properties(int page);
    int serial = 0;
    static std::shared_ptr<Document> open(const QUrl &url);
    QImage render(int page, int width, int layer = 0, bool *fallback = nullptr);
};

class Pages : public QQuickImageProvider {
    Q_OBJECT
public:
    Pages() : QQuickImageProvider(Image, ForceAsynchronousImageLoading) {}
    void setDocument(std::shared_ptr<Document> doc) {
        QMutexLocker lock(&mutex);
        active.swap(doc);
    }
    QImage requestImage(const QString &, QSize *, const QSize &) override;

signals:
    void layerMissing(int serial, int page, int layer);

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
    Q_PROPERTY(bool nativeMenus READ nativeMenus CONSTANT)
    Q_PROPERTY(bool systemDark READ systemDark NOTIFY systemDarkChanged)
    Q_PROPERTY(int theme MEMBER theme WRITE setTheme NOTIFY themeChanged)
public:
    Reader(const QString &folder, Pages *pages);
    ~Reader() override;
    QVariantList recent() const;
    QVariantMap book;
    QString error;
    bool busy = false;
    int theme = 2;
    bool nativeMenus() const;
    bool systemDark() const;
    Q_INVOKABLE void inspect(int page);
    Q_INVOKABLE void watchGestures(QObject *window);
    bool eventFilter(QObject *, QEvent *) override;
    void setTheme(int value);
    Q_INVOKABLE void resume();
    Q_INVOKABLE void open(const QUrl &url);
    Q_INVOKABLE void save(int page, double fraction, double zoom, double horizontal);
    Q_INVOKABLE void saveDisplay(const QVariantMap &options);
    Q_INVOKABLE void back();
    Q_INVOKABLE void forget(const QString &path);
signals:
    void menuRequested();
    void replacingBook();
    void changed();
    void themeChanged();
    void layerMissing(int serial, int page, int layer);
    void systemDarkChanged();
    void smartZoom(QPointF position);
    void inspected(int page, QVariantMap details);

private:
    std::weak_ptr<Document> current;
    bool altPressed = false;
    QString root;
    Pages *provider;
    QSqlDatabase db;
    QSettings settings;
    int serial = 0;
};
