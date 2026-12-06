#include "storage.hpp"

#include <cstdlib>
#include <fstream>
#include <system_error>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOGDI
#define NOUSER
#include <windows.h>
#endif

namespace boo {

std::filesystem::path profilePath() {
#ifdef _WIN32
    const auto size = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);
    if (size) {
        std::wstring local(size, L'\0');
        const auto length = GetEnvironmentVariableW(L"LOCALAPPDATA", local.data(), size);
        if (length && length < size) {
            local.resize(length);
            return std::filesystem::path(local) / "BooMoonDoor" / "profile.txt";
        }
    }
#else
    if (const char* xdg = std::getenv("XDG_DATA_HOME")) {
        if (*xdg) return std::filesystem::path(xdg) / "boo-moon-door" / "profile.txt";
    }
    if (const char* home = std::getenv("HOME")) {
        if (*home) return std::filesystem::path(home) / ".local/share/boo-moon-door/profile.txt";
    }
#endif
    return std::filesystem::path("boo-moon-door-profile.txt");
}

Profile loadProfile(const std::filesystem::path& path) {
    std::ifstream file(path);
    Profile p;
    std::string magic;
    if (!(file >> magic) || magic != "BOO_1") return {};
    if (!(file >> p.options.volume >> p.options.shake >> p.options.fullscreen)) return {};
    if (p.options.volume < 0 || p.options.volume > 10) p.options.volume = 7;
    if (!(file >> p.hasRun >> p.run.stage >> p.run.checkpoint >> p.run.keys >>
          p.run.motes >> p.run.previousMotes >> p.run.deaths) || !validProgress(p.run)) {
        p.hasRun = false;
        p.run = {};
    }
    return p;
}

bool saveProfile(const std::filesystem::path& path, const Profile& p) {
    std::error_code error;
    if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path(), error);
    if (error) return false;
    auto temp = path;
    temp += ".tmp";
    std::ofstream file(temp, std::ios::trunc);
    file << "BOO_1\n" << p.options.volume << ' ' << p.options.shake << ' ' << p.options.fullscreen << '\n'
         << p.hasRun << ' ' << p.run.stage << ' ' << p.run.checkpoint << ' ' << p.run.keys << ' '
         << p.run.motes << ' ' << p.run.previousMotes << ' ' << p.run.deaths << '\n';
    file.close();
    if (!file) return false;
    std::filesystem::rename(temp, path, error);
    return !error;
}

} // namespace boo
