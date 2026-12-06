#pragma once

#include "game.hpp"
#include "raylib.h"

#include <array>
#include <filesystem>

namespace boo {

class Audio {
public:
    explicit Audio(const std::filesystem::path& assets);
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;
    void update(int volume);
    void react(std::uint32_t events);
    void select();

private:
    std::array<Sound, static_cast<std::size_t>(Event::Count)> cues{};
    Sound ui{};
    Music score{};
    float volume{0.7f};
    bool ready{};
};

} // namespace boo
