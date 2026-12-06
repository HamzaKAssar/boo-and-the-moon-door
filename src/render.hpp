#pragma once

#include "game.hpp"
#include "raylib.h"

#include <array>
#include <filesystem>
#include <vector>

namespace boo {

enum class Screen { Title, Play, Pause, Settings, Controls, Ending };

struct Options {
    int volume{7};
    bool shake{true};
    bool fullscreen{false};
};

class Renderer {
public:
    explicit Renderer(const std::filesystem::path& assets);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void drawWorld(const Game& game, bool shake) const;
    void drawMenu(Screen screen, int cursor, bool canContinue, const Options& options,
                  const Game& game, bool confirming, float time) const;
    void react(Game& game, std::uint32_t events);
    void update(float dt);
    void clearEffects() { particles.clear(); }

private:
    struct Particle { Vec pos, velocity; Color color; float life, duration, size; };
    std::vector<Particle> particles;
    unsigned particleSeed{1};
    std::array<Texture2D, LevelCount> scenery{};
    Font display{}, body{};

    void backdrop(int stage, float pan, float time, bool title) const;
    void hud(const Game& game) const;
    void text(const char* value, float x, float y, float size, Color color, bool serif = false) const;
    void centered(const char* value, float x, float y, float size, Color color, bool serif = false) const;
    void button(const char* label, float x, float y, float w, bool active, bool enabled = true) const;
};

inline constexpr Color Ink{12, 16, 27, 255};
inline constexpr Color Paper{250, 238, 205, 255};
inline constexpr Color Gold{247, 197, 109, 255};
inline constexpr Color Mist{184, 199, 209, 255};
inline constexpr Color Aqua{129, 237, 220, 255};
inline constexpr Color Coral{255, 122, 107, 255};

} // namespace boo
