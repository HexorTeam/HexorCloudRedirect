#pragma once
#include <QString>
#include <QDir>
#include <QFile>
#include <QStringList>
#include <unistd.h>
#include <cstdlib>

// Real home dir (Flatpak remaps QDir::homePath to the sandbox).
inline QString realHomePath()
{
    if (QFile::exists("/.flatpak-info")) {
        // Try HOST_HOME environment variable first
        const char* hostHome = std::getenv("HOST_HOME");
        if (hostHome && hostHome[0])
            return QString::fromUtf8(hostHome);

        // Parse real home from /etc/passwd
        QFile passwd("/etc/passwd");
        if (passwd.open(QIODevice::ReadOnly | QIODevice::Text)) {
            uid_t uid = getuid();
            while (!passwd.atEnd()) {
                QString line = passwd.readLine();
                QStringList fields = line.split(':');
                if (fields.size() >= 6 && fields[2].toULongLong() == static_cast<qulonglong>(uid))
                    return fields[5];
            }
        }

        // Last resort: strip the .var/app/<app-id> suffix
        QString sandboxHome = QDir::homePath();
        int varAppIdx = sandboxHome.indexOf("/.var/app/");
        if (varAppIdx > 0)
            return sandboxHome.left(varAppIdx);
    }
    return QDir::homePath();
}

inline bool inFlatpak()
{
    static const bool cached = QFile::exists("/.flatpak-info");
    return cached;
}

inline QString xdgConfigHome()
{
    if (!inFlatpak()) {
        const char* xdg = std::getenv("XDG_CONFIG_HOME");
        if (xdg && xdg[0] == '/')
            return QString::fromUtf8(xdg);
    }
    return realHomePath() + "/.config";
}

inline QString xdgDataHome()
{
    if (!inFlatpak()) {
        const char* xdg = std::getenv("XDG_DATA_HOME");
        if (xdg && xdg[0] == '/')
            return QString::fromUtf8(xdg);
    }
    return realHomePath() + "/.local/share";
}

// ponytail: whole-directory fallback until the client migrates; never move user data here.
inline QString localNamespaceDir(const QString &parent, const QString &legacyName)
{
    const QString preferred = parent + "/HexorCloudRedirect";
    const QString legacy = parent + "/" + legacyName;
    return !QFile::exists(preferred) && QDir(legacy).exists() ? legacy : preferred;
}

inline QString crConfigDir()
{
    return localNamespaceDir(xdgConfigHome(), "CloudRedirect");
}

inline QString crDataDir()
{
    return localNamespaceDir(xdgDataHome(), "CloudRedirect");
}

// Steam root, same probe order as the Linux hook (DetectSteamPath): the hook
// lives here so LD_PRELOAD/HexorSteamTools find it without extra config.
inline QString steamRootDir()
{
    const QString home = realHomePath();
    QStringList candidates = {
        home + "/.local/share/Steam",
        home + "/.var/app/com.valvesoftware.Steam/.local/share/Steam",
        home + "/.steam/debian-installation",
        home + "/.steam/steam",
    };
    for (const QString& c : candidates)
        if (QDir(c).exists()) return c;
    return home + "/.local/share/Steam";
}
