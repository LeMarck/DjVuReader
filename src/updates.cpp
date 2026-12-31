#include "updates.h"
#include "installer.h"
#include <QCoreApplication>
#include <QDesktopServices>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QTimer>
#include <QMetaEnum>
#ifdef Q_OS_WIN
#include <windows.h>
#endif
#include <QVersionNumber>

static const QString releases = QStringLiteral("https://github.com/LeMarck/DjVuReader/releases/");

Release::Package Release::package() {
#if defined(Q_OS_MACOS) && defined(Q_PROCESSOR_ARM_64)
    return Package::Mac;
#elif defined(Q_OS_WIN) && defined(Q_PROCESSOR_X86_64)
    // QSettings can create an empty uninstall key even during a read.
    wchar_t icon[32768]{};
    DWORD bytes = sizeof(icon);
    const auto status = RegGetValueW(
        HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\OpenReader.DjVuReader",
        L"DisplayIcon", RRF_RT_REG_SZ, nullptr, icon, &bytes);
    if (status == ERROR_SUCCESS &&
        QFileInfo(QString::fromWCharArray(icon)) == QFileInfo(QCoreApplication::applicationFilePath()))
        return Package::Setup;
    return Package::Portable;
#elif defined(Q_OS_LINUX) && defined(Q_PROCESSOR_X86_64)
    if (QCoreApplication::applicationFilePath() == "/usr/bin/djvureader" &&
        QFileInfo::exists("/var/lib/dpkg/info/djvureader.list"))
        return Package::Debian;
    if (QFileInfo::exists(QCoreApplication::applicationDirPath() + "/../share/djvureader/appimage"))
        return Package::AppImage;
#endif
    return Package::Other;
}

static QString assetName(Release::Package package, const QString &version) {
    const QString prefix = "DjVuReader-" + version;
    switch (package) {
    case Release::Package::Mac:
        return prefix + "-macOS-arm64.dmg";
    case Release::Package::Setup:
        return prefix + "-Windows-x64-Setup.exe";
    case Release::Package::Portable:
        return prefix + "-Windows-x64.zip";
    case Release::Package::AppImage:
        return prefix + "-x86_64.AppImage";
    case Release::Package::Debian:
        return "djvureader_" + version + "-1_amd64.deb";
    default:
        return {};
    }
}

Release Release::parse(const QByteArray &data, const QString &installed, Package package) {
    const auto json = QJsonDocument::fromJson(data).object();
    const QString tag = json["tag_name"].toString();
    static const QRegularExpression stable(R"(^v(0|[1-9]\d{0,8})\.(0|[1-9]\d{0,8})\.(0|[1-9]\d{0,8})\z)");
    Release result;
    if (!stable.match(tag).hasMatch() || json["draft"].toBool(true) || json["prerelease"].toBool(true)) {
        result.error = QCoreApplication::translate("Reader", "GitHub не вернул данные стабильного выпуска.");
        return result;
    }
    const QString version = tag.mid(1);
    if (QVersionNumber::fromString(version) <= QVersionNumber::fromString(installed))
        return result;

    result.version = version;
    result.packageType = package;
    // The leading section is readable by older clients. Skip downloads and build metadata.
    const auto lines = json["body"].toString().split('\n');
    QString *section = &result.notes;
    for (const auto &line : lines) {
        if (line.startsWith("## "))
            section = line.trimmed() == "## What's new" ? &result.englishNotes : nullptr;
        else if (section)
            *section += line.trimmed() + '\n';
    }
    result.notes = result.notes.trimmed();
    result.englishNotes = result.englishNotes.trimmed();
    const QString name = assetName(package, version);
    const QString url = releases + "download/" + tag + "/" + name;
    for (const auto &item : json["assets"].toArray()) {
        const auto asset = item.toObject();
        if (!name.isEmpty() && asset["name"].toString() == name && asset["state"].toString() == "uploaded" &&
            asset["browser_download_url"].toString() == url) {
            result.download = QUrl(url);
            const auto digest = asset["digest"].toString();
            static const QRegularExpression sha256(R"(^sha256:[0-9a-f]{64}\z)");
            if (sha256.match(digest).hasMatch())
                result.digest = QByteArray::fromHex(digest.mid(7).toLatin1());
            result.size = asset["size"].toInteger();
            break;
        }
    }
    return result;
}

Updates::Updates(const QString &folder, QNetworkAccessManager *network)
    : settings(folder + "/session.ini", QSettings::IniFormat), manager(network) {
    Installer::target(Release::package());
}

void Updates::startup() {
    // Remove settings left by older versions and preview builds.
    settings.remove("updates/automatic");
    settings.remove("updates/lastAttempt");
    check();
}

void Updates::check() {
    if (checking || transferring())
        return;
    checking = true;
    release.error.clear();
    emit changed();
    if (!manager)
        manager = new QNetworkAccessManager(this);
    QNetworkRequest request(QUrl("https://api.github.com/repos/LeMarck/DjVuReader/releases/latest"));
    request.setRawHeader("User-Agent", "DjVuReader");
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    auto reply = manager->get(request);
    QTimer::singleShot(15000, reply, [reply] {
        if (reply->isRunning())
            reply->abort();
    });
    // Bound the buffered JSON, including when there is no Content-Length.
    constexpr qint64 limit = 2LL * 1024 * 1024;
    reply->setReadBufferSize(limit + 1);
    connect(reply, &QNetworkReply::readyRead, reply, [reply] {
        if (reply->bytesAvailable() > limit)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        Release next;
        if (reply->bytesAvailable() > limit)
            next.error = QCoreApplication::translate("Reader", "Слишком большой ответ GitHub.");
        else if (status == 403 || status == 429)
            next.error = QCoreApplication::translate("Reader", "GitHub ограничил запросы. Попробуйте позже.");
        else if (reply->error() != QNetworkReply::NoError || status != 200)
            next.error = QCoreApplication::translate(
                "Reader", "Не удалось связаться с GitHub. Проверьте подключение и повторите попытку.");
        else
            next =
                Release::parse(reply->readAll(), QCoreApplication::applicationVersion(), Release::package());
        if (next.error.isEmpty())
            release = next;
        else
            release.error = next.error;
        checking = false;
        emit changed();
        if (release.error.isEmpty() && !release.version.isEmpty())
            emit available();
    });
}

bool Updates::canInstall() const {
    return release.verifiable() && !Installer::target(release.packageType).isEmpty();
}

bool Updates::installing() const {
    return installer && installer->phase != Installer::Downloading;
}
QString Updates::phase() const {
    return installer
               ? QString::fromLatin1(QMetaEnum::fromType<Installer::Phase>().valueToKey(installer->phase))
               : QString();
}
int Updates::progress() const {
    return installer ? installer->progress : 0;
}

void Updates::clearError() {
    if (!release.error.isEmpty()) {
        release.error.clear();
        emit changed();
    }
}

void Updates::install(bool dark, bool english) {
    if (checking || transferring() || !canInstall())
        return;
    release.error.clear();
    installer = new Installer(this);
    installer->dark = dark;
    installer->english = english;
    connect(installer, &Installer::changed, this, &Updates::changed);
    connect(installer, &Installer::finished, this, [this](const QString &error) {
        const bool cancelled = installer->wasCancelled();
        installer->deleteLater();
        installer = nullptr;
        release.error = cancelled ? QCoreApplication::translate("Reader", "Загрузка отменена.") : error;
        emit changed();
    });
    emit changed();
    installer->start(manager, release);
}

void Updates::cancel() {
    if (installer)
        installer->cancel();
}

bool Updates::download() {
    if (checking || transferring() || version().isEmpty())
        return false;
    const auto url = direct() ? release.download : QUrl(releases + "tag/v" + version());
    if (QDesktopServices::openUrl(url)) {
        release.error.clear();
        emit changed();
        return true;
    }
    release.error = QCoreApplication::translate("Reader", "Не удалось открыть браузер.");
    emit changed();
    return false;
}
