#pragma once

#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

namespace boo {

constexpr int ViewWidth = 1280;
constexpr int ViewHeight = 720;
constexpr float Tick = 1.0f / 120.0f;
constexpr int MaxHealth = 5;
constexpr int DragonHealth = 27;
constexpr unsigned AllKeys = 0b111;

struct Vec { float x{}, y{}; };
struct Box { float x{}, y{}, w{}, h{}; };
bool overlaps(Box a, Box b);
Vec center(Box box);

struct Lift {
    Box rail;
    float travel, speed, offset;
    Box at(float time) const;
};

struct Patrol {
    float left, right, floor, offset;
    bool shooter;
};

struct SockTrap { float x, top, bottom, offset; };
struct Hint { float x; const char* title; const char* text; };

struct Level {
    const char* name;
    const char* subtitle;
    float width;
    Vec spawn;
    std::vector<Box> stone;
    std::vector<Box> ladders;
    std::vector<Box> spikes;
    std::vector<Lift> lifts;
    std::vector<Patrol> patrols;
    std::vector<SockTrap> socks;
    std::vector<Vec> keys;
    std::vector<Vec> motes;
    std::vector<Vec> portals;
    std::vector<Hint> hints;
    Vec checkpoint;
    Vec exit;
};

constexpr int LevelCount = 3;
const Level& levelAt(int index);

struct Input {
    float move{}, climb{};
    bool jump{}, releaseJump{}, dash{}, fire{}, interact{};
    bool restart{};
};

struct Progress {
    int stage{};
    bool checkpoint{};
    unsigned keys{}, motes{};
    int previousMotes{}, deaths{};
    bool operator==(const Progress&) const = default;
};
bool validProgress(const Progress& progress);

struct Player {
    Box box{};
    Vec velocity{};
    int hp{MaxHealth}, facing{1}, support{-1};
    bool grounded{}, airJump{true}, climbing{};
    float invulnerable{}, coyote{}, jumpBuffer{}, dashTime{}, dashCooldown{}, shotCooldown{};
};

struct Minion {
    Box box{};
    int hp{2}, facing{1};
    float timer{};
};

enum class ShotKind { Spark, Spore, Ember, Wave };
struct Shot {
    Vec pos{}, velocity{};
    float life{}, radius{};
    ShotKind kind{};
};

enum class Attack { Fan, Wave, Rain };
struct Dragon {
    int hp{DragonHealth}, sequence{};
    float clock{2.0f}, flash{}, awake{};
    Attack attack{Attack::Fan};
    bool warning{};
};

enum class Event { Jump, Dash, Fire, Collect, Key, Hit, Hurt, Portal, Checkpoint, Dragon, Victory, Count };

class Game {
public:
    explicit Game(Progress progress = {});
    void update(const Input& input);
    bool near(Vec point, float distance = 48.0f) const;
    int stageMotes() const;
    int totalMotes() const;
    int phase() const;
    float sockPhase(const SockTrap& trap) const;
    Box sockBox(const SockTrap& trap) const;
    float beamPhase() const;
    Box dragonBody() const;
    Box dragonCore() const;
    std::uint32_t takeEvents();
    void reload();

    const Level& level() const { return levelAt(progress.stage); }
    Progress progress, saved;
    Player player{};
    Dragon dragon{};
    std::vector<Minion> minions;
    std::vector<Shot> shots;
    float time{}, camera{}, shake{}, noticeTime{}, banner{};
    std::string_view notice;
    bool won{};

private:
    std::uint32_t events{};
    void notify(std::string_view text);
    void emit(Event event);
    void hurt(int direction);
    void resetRoom();
    void movePlayer(const Input& input);
    void updateMinions();
    void updateDragon();
    void updateShots();
    void interact(const Input& input);
};

} // namespace boo
