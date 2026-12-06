#pragma once

#include "render.hpp"

namespace boo {

struct Profile {
    Options options{};
    bool hasRun{};
    Progress run{};
};

std::filesystem::path profilePath();
Profile loadProfile(const std::filesystem::path& path);
bool saveProfile(const std::filesystem::path& path, const Profile& profile);

} // namespace boo
