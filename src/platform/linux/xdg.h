#pragma once
#include <sys/stat.h>
#include <cerrno>
#include <cstdlib>
#include <string>
#include <pwd.h>
#include <unistd.h>


inline bool InFlatpak() {
    static const bool cached = (access("/.flatpak-info", F_OK) == 0);
    return cached;
}

inline std::string XdgHome() {
    const char* home = getenv("HOME");
    if (home && home[0]) return home;
    struct passwd* pw = getpwuid(getuid());
    if (pw && pw->pw_dir) return pw->pw_dir;
    return "/tmp";
}

inline std::string XdgConfigHome() {
    if (!InFlatpak()) {
        const char* xdg = getenv("XDG_CONFIG_HOME");
        if (xdg && xdg[0] && xdg[0] == '/') return xdg;
    }
    return XdgHome() + "/.config";
}

inline std::string XdgDataHome() {
    if (!InFlatpak()) {
        const char* xdg = getenv("XDG_DATA_HOME");
        if (xdg && xdg[0] && xdg[0] == '/') return xdg;
    }
    return XdgHome() + "/.local/share";
}

inline std::string CrConfigDir() {
    const auto preferred = XdgConfigHome() + "/HexorCloudRedirect";
    const auto legacy = XdgConfigHome() + "/CloudRedirect";
    struct stat st;
    if (stat(preferred.c_str(), &st) == 0 || errno != ENOENT) return preferred;
    return stat(legacy.c_str(), &st) == 0 && S_ISDIR(st.st_mode) ? legacy : preferred;
}
