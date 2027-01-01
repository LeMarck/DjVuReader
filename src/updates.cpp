#include "updates.h"
#include <QCryptographicHash>
#include <QMap>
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
    // Reproduce packaging/release.py exactly. Include the selected asset in the
    // same sorted, unambiguous set that the trusted workflow verified.
    QMap<QString, QByteArray> manifest;
    static const QRegularExpression safeName(R"(^[A-Za-z0-9._-]{1,160}\z)");
    static const QRegularExpression digestPattern(R"(^sha256:[0-9a-f]{64}\z)");
    for (const auto &item : json["assets"].toArray()) {
        const auto asset = item.toObject();
        const auto filename = asset["name"].toString();
        if (filename == "SHA256SUMS.txt")
            continue;
        const auto checksum = asset["digest"].toString();
        if (!safeName.match(filename).hasMatch() || manifest.contains(filename) ||
            !digestPattern.match(checksum).hasMatch()) {
            manifest.clear();
            break;
        }
        manifest.insert(filename, checksum.mid(7).toLatin1());
    }
    QCryptographicHash sum(QCryptographicHash::Sha256);
    for (auto it = manifest.cbegin(); it != manifest.cend(); ++it)
        sum.addData(it.value() + "  " + it.key().toLatin1() + "\n");
    if (!manifest.isEmpty())
        result.manifestDigest = sum.result();
    const QString name = assetName(package, version);
    const QString url = releases + "download/" + tag + "/" + name;
    for (const auto &item : json["assets"].toArray()) {
        const auto asset = item.toObject();
        if (!name.isEmpty() && asset["name"].toString() == name && asset["state"].toString() == "uploaded" &&
            asset["browser_download_url"].toString() == url) {
            result.download = QUrl(url);
            const auto digest = asset["digest"].toString();
            if (digestPattern.match(digest).hasMatch())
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

// Use only the tagged release's changelog. Missing or malformed history must
// never delay an offer or replace its release notes with partial metadata.
static QString changesSince(const QByteArray &data, const QString &installed, const QString &latest) {
    const auto current = QVersionNumber::fromString(installed);
    const auto target = QVersionNumber::fromString(latest);
    static const QRegularExpression heading(
        R"(^## ((?:0|[1-9]\d{0,8})\.(?:0|[1-9]\d{0,8})\.(?:0|[1-9]\d{0,8})) — .+\z)");
    const auto text = QString::fromUtf8(data);
    if (text.contains(QChar::ReplacementCharacter) || text.contains(QChar::Null))
        return {};
    QVersionNumber previous;
    QStringList lines;
    int count = 0;
    bool hasNotes = false;
    for (const auto &raw : text.split('\n')) {
        const auto line = raw.trimmed();
        if (line.startsWith("## ")) {
            const auto match = heading.match(line);
            if (!match.hasMatch())
                return {};
            const auto version = QVersionNumber::fromString(match.captured(1));
            if (count == 0 ? version != target : (!hasNotes || version >= previous))
                return {};
            // The installed release is the boundary proving we received
            // the entire range, even if a truncated response ends on a bullet.
            if (version <= current)
                return version == current && count > 1 ? lines.join('\n') : QString();
            previous = version;
            ++count;
            hasNotes = false;
            lines.append(line);
        } else if (count > 0 && !line.isEmpty()) {
            if (!line.startsWith("- ") && !line.startsWith("* "))
                return {};
            hasNotes = true;
            lines.append(line);
        }
        if (lines.size() > 200)
            return {};
    }
    return {};
}

void Updates::fetchHistory(bool english) {
    const auto file = english ? QStringLiteral("CHANGELOG.en.md") : QStringLiteral("CHANGELOG.md");
    QNetworkRequest request(
        QUrl("https://raw.githubusercontent.com/LeMarck/DjVuReader/v" + version() + "/" + file));
    request.setRawHeader("User-Agent", "DjVuReader");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    auto reply = manager->get(request);
    constexpr qint64 limit = 512LL * 1024;
    reply->setReadBufferSize(limit + 1);
    connect(reply, &QNetworkReply::readyRead, reply, [reply] {
        if (reply->bytesAvailable() > limit)
            reply->abort();
    });
    QTimer::singleShot(10000, reply, [reply] {
        if (reply->isRunning())
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, english, id = generation] {
        reply->deleteLater();
        if (id != generation || reply->error() != QNetworkReply::NoError ||
            reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200 ||
            reply->bytesAvailable() > limit)
            return;
        const auto notes = changesSince(reply->readAll(), QCoreApplication::applicationVersion(), version());
        if (!notes.isEmpty()) {
            (english ? release.englishNotes : release.notes) = notes;
            emit changed();
        }
    });
}

void Updates::check() {
    if (checking || transferring())
        return;
    ++generation;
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
        if (next.error.isEmpty()) {
            release = next;
            issue = direct() && !release.verifiable() ? Failure::Verification : Failure::None;
            const auto current = QVersionNumber::fromString(QCoreApplication::applicationVersion());
            const QVersionNumber successor(current.majorVersion(), current.minorVersion(),
                                           current.microVersion() + 1);
            if (!current.isNull() && QVersionNumber::fromString(version()) > successor) {
                fetchHistory(false);
                fetchHistory(true);
            }
        } else {
            release.error = next.error;
        }
        checking = false;
        emit changed();
        if (release.error.isEmpty() && !release.version.isEmpty())
            emit available();
    });
}

QString Updates::failure() const {
    return QString::fromLatin1(QMetaEnum::fromType<Failure>().valueToKey(static_cast<int>(issue)));
}

bool Updates::canInstall() const {
    return issue == Failure::None && release.verifiable() &&
           !Installer::target(release.packageType).isEmpty();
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
        if (!cancelled && !error.isEmpty()) {
            if (installer->phase == Installer::Verifying)
                issue = Failure::Verification;
            else if (installer->phase == Installer::Installing)
                issue = Failure::Installation;
            else if (installer->phase != Installer::Downloading) {
                issue = Failure::Restart;
                restored = installer->phase == Installer::Restarting;
            }
        }
        installer->deleteLater();
        installer = nullptr;
        // The popup translates typed failures dynamically and reserves error
        // for transient feedback (network, cancellation or opening the browser).
        if (issue == Failure::None)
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
    if (checking || transferring() || version().isEmpty() || issue == Failure::Verification ||
        issue == Failure::Restart || canInstall())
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
