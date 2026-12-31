#pragma once
#include <QObject>
#include <QSettings>
#include <QUrl>

class QNetworkAccessManager;
class Installer;

struct Release {
    enum class Package { Mac, Setup, Portable, AppImage, Debian, Other };
    QString version;
    QString notes;
    QString englishNotes;
    QUrl download;
    QString error;
    Package packageType = Package::Other;
    QByteArray digest;
    qint64 size = 0;
    bool verifiable() const { return digest.size() == 32 && size > 0 && size <= 512LL * 1024 * 1024; }
    static Package package();
    static Release parse(const QByteArray &data, const QString &installed, Package package);
};

class Updates : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString version READ version NOTIFY changed)
    Q_PROPERTY(QString notes READ notes NOTIFY changed)
    Q_PROPERTY(QString englishNotes READ englishNotes NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool canInstall READ canInstall NOTIFY changed)
    Q_PROPERTY(bool transferring READ transferring NOTIFY changed)
    Q_PROPERTY(bool installing READ installing NOTIFY changed)
    Q_PROPERTY(QString phase READ phase NOTIFY changed)
    Q_PROPERTY(int progress READ progress NOTIFY changed)
    Q_PROPERTY(bool direct READ direct NOTIFY changed)
public:
    explicit Updates(const QString &folder, QNetworkAccessManager *network = nullptr);
    bool busy() const { return checking; }
    QString version() const { return release.version; }
    QString notes() const { return release.notes.isEmpty() ? release.englishNotes : release.notes; }
    QString englishNotes() const { return release.englishNotes; }
    QString error() const { return release.error; }
    bool direct() const { return !release.download.isEmpty(); }
    bool canInstall() const;
    bool transferring() const { return installer != nullptr; }
    bool installing() const;
    QString phase() const;
    int progress() const;
    void startup();
    Q_INVOKABLE void install(bool dark, bool english);
    Q_INVOKABLE void clearError();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void check();
    Q_INVOKABLE bool download();
signals:
    void changed();
    void available();

private:
    QSettings settings;
    QNetworkAccessManager *manager;
    Release release;
    Installer *installer = nullptr;
    bool checking = false;
};
