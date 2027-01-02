#pragma once
#include "documentwatch.h"
#include <QtCore>
#include <atomic>
#include <QQuickImageProvider>
#include <QSqlDatabase>

struct Document {
    struct Impl;
    std::shared_ptr<Impl> data;
    QString path, title, error;
    QByteArray fingerprint;
    DocumentWatch::Revision revision;
    QVariantList ratios, outline;
    QStringList labels;
    struct SearchResult {
        QString state;
        QVariantList matches;
        bool limited = false;
    };
    SearchResult search(const QString &term, bool matchCase, bool whole, const std::atomic_bool &cancelled);
    QVariantList links(int page);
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
    void rendered(int serial, int page);
    void cropReady(int serial, int page, int turns, int layer, QRectF rect);
    void layerMissing(int serial, int page, int layer);

private:
    QMutex mutex;
    std::shared_ptr<Document> active;
};

class Reader : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList matches READ matches NOTIFY searchChanged)
    Q_PROPERTY(QString searchState READ searchState NOTIFY searchChanged)
    Q_PROPERTY(bool matchesLimited READ matchesLimited NOTIFY searchChanged)
    Q_PROPERTY(QVariantList recent READ recent NOTIFY changed)
    Q_PROPERTY(QVariantMap book MEMBER book NOTIFY changed)
    Q_PROPERTY(QVariantList tabs READ tabs NOTIFY tabsChanged)
    Q_PROPERTY(int activeTab MEMBER activeTab NOTIFY tabsChanged)
    Q_PROPERTY(int lastTab MEMBER lastTab NOTIFY tabsChanged)
    Q_PROPERTY(int pendingCount READ pendingCount NOTIFY changed)
    Q_PROPERTY(bool busy MEMBER busy NOTIFY changed)
    Q_PROPERTY(QString error MEMBER error NOTIFY changed)
    Q_PROPERTY(bool nativeMenus READ nativeMenus CONSTANT)
    Q_PROPERTY(bool systemDark READ systemDark NOTIFY systemDarkChanged)
    Q_PROPERTY(bool english READ english NOTIFY languageChanged)
    Q_PROPERTY(int language MEMBER language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(bool startInLibrary MEMBER startInLibrary WRITE setStartInLibrary NOTIFY startupChanged)
    Q_PROPERTY(
        bool systemRecentEnabled MEMBER systemRecentEnabled WRITE setSystemRecentEnabled NOTIFY changed)
    Q_PROPERTY(bool hasHistory READ hasHistory NOTIFY changed)
    Q_PROPERTY(bool privateBook READ isPrivate NOTIFY changed)
    Q_PROPERTY(bool fileChanged READ hasFileChanged NOTIFY changed)
    Q_PROPERTY(int theme MEMBER theme WRITE setTheme NOTIFY themeChanged)
    Q_PROPERTY(
        int thumbnailColumns MEMBER thumbnailColumns WRITE setThumbnailColumns NOTIFY thumbnailColumnsChanged)
public:
    Reader(const QString &folder, Pages *pages);
    ~Reader() override;
    QVariantList recent() const;
    QStringList recentPaths(int limit);
    void hideSystemRecent(const QString &path);
    QVariantMap book;
    QString error;
    bool busy = false;
    int theme = 2;
    int thumbnailColumns = 2;
    int language = 0;
    bool startInLibrary = false;
    bool systemRecentEnabled = true;
    bool privateBook = false;
    bool fileChanged = false;
    bool isPrivate() const { return privateBook; }
    bool hasFileChanged() const { return fileChanged; }
    bool hasHistory() const;
    void setSystemRecentEnabled(bool value);
    Q_INVOKABLE void refreshHistory();
    Q_INVOKABLE bool clearHistory();
    Q_INVOKABLE void openPrivate(const QUrl &url);
    Q_INVOKABLE void reload();
    Q_INVOKABLE void dismissFileChange();
    void setLanguage(int value);
    void setStartInLibrary(bool value);
    bool english() const;
    static bool systemEnglish(const QStringList &languages);
    bool nativeMenus() const;
    bool systemDark() const;
    QVariantList matches() const { return results.matches; }
    QString searchState() const { return results.state; }
    bool matchesLimited() const { return results.limited; }
    Q_INVOKABLE void search(const QString &term, bool matchCase, bool whole);
    Q_INVOKABLE void requestLinks(int page);
    Q_INVOKABLE void inspect(int page);
    Q_INVOKABLE void watchGestures(QObject *window);
    bool eventFilter(QObject *, QEvent *) override;
    void setTheme(int value);
    void setThumbnailColumns(int value);
    Q_INVOKABLE void resume();
    QVariantList tabs() const;
    int activeTab = -1;
    int lastTab = -1;
    Q_INVOKABLE void selectTab(int index);
    Q_INVOKABLE void closeTab(int index);
    Q_INVOKABLE void openFiles(const QList<QUrl> &urls);
    Q_INVOKABLE void open(const QUrl &url);
    Q_INVOKABLE void save(int page, double fraction, double zoom, double horizontal);
    Q_INVOKABLE void saveDisplay(const QVariantMap &options);
    Q_INVOKABLE void back();
    int pendingCount() const { return static_cast<int>(pending.size()); }
    Q_INVOKABLE void undoForget();
    Q_INVOKABLE void relocate(const QUrl &url, const QString &previous);
    Q_INVOKABLE void pasteFile();
    Q_INVOKABLE bool reveal(const QString &path);
    Q_INVOKABLE void copyPath();
    Q_INVOKABLE void forget(const QString &path);
signals:
    void tabsChanged();
    void searchChanged();
    void linksReady(int serial, int page, QVariantList links);
    void menuRequested();
    void replacingBook(bool saveCurrent);
    void changed();
    void languageChanged();
    void startupChanged();
    void themeChanged();
    void thumbnailColumnsChanged();
    void cropReady(int serial, int page, int turns, int layer, QRectF rect);
    void layerMissing(int serial, int page, int layer);
    void systemDarkChanged();
    void smartZoom(QPointF position);
    void inspected(int page, QVariantMap details);

private:
    Document::SearchResult results{"idle", {}};
    QTimer searchDelay;
    std::shared_ptr<std::atomic_bool> cancellation;
    QList<int> linkQueue;
    void fetchLinks();
    std::weak_ptr<Document> current;
    bool pendingRemoval(const QString &path, qint64 stamp) const;
    // Keep only small reading state while the document and its images are unloaded.
    struct Tab {
        int id;
        QString path;
        bool privateBook;
        QVariantMap state;
        int visit = 0;
    };
    QList<Tab> openTabs;
    int nextTabId = 0;
    int findTab(const QString &path, bool isPrivate) const;
    void removeTab(int index);
    void detachBook();
    void retireTabs();
    void storeTabs();
    QString ownedLast;
    QList<QUrl> remainingFiles;
    QList<int> closeCandidates;
    QStringList fileErrors;
    enum class OpenMode { Normal, Private, Restore, Reload, Select };
    void load(const QUrl &url, const QString &previous, OpenMode mode, const QString *batchSession = nullptr);
    void activate(const std::shared_ptr<Document> &doc, OpenMode mode, bool transient,
                  const QString &previous);
    QVariantMap savedState(const QString &path) const;
    QVariantMap sessionState;
    QString historySession;
    qint64 historyVersion = -1;
    bool canRecord(const QString &session);
    void revokeSessions();
    DocumentWatch fileWatch;
    QTimer restoreGuard;
    int restorePage = -1;
    void finishRestore();
    void clearResume();
    void finishRemoval();
    bool record(const Document &doc, const QString &previous);
    QSet<QString> missing;
    QHash<QString, qint64> pending;
    const QString removalOwner = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QTimer removal;
    bool altPressed = false;
    QString root;
    Pages *provider;
    QSqlDatabase db;
    QSettings settings;
    int serial = 0;
};
