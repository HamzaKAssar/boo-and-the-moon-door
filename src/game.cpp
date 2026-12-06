#include "game.hpp"

#include <algorithm>
#include <bit>
#include <cmath>

namespace boo {
namespace {

constexpr float PlayerWidth = 28;
constexpr float PlayerHeight = 48;
constexpr Box Beam{2157, 574, 131, 16};

float approach(float now, float target, float amount) {
    return now + std::clamp(target - now, -amount, amount);
}

unsigned maskFor(std::size_t size) { return (1u << size) - 1u; }

Box shotBox(const Shot& shot) {
    return {shot.pos.x - shot.radius, shot.pos.y - shot.radius, shot.radius * 2, shot.radius * 2};
}

bool above(Box body, Box floor) {
    return body.x + body.w > floor.x + 1 && body.x < floor.x + floor.w - 1;
}

bool collectAt(Box player, Vec pos) {
    return overlaps(player, {pos.x - 15, pos.y - 14, 30, 28});
}

} // namespace

bool overlaps(Box a, Box b) {
    return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
}

Vec center(Box box) { return {box.x + box.w / 2, box.y + box.h / 2}; }

Box Lift::at(float time) const {
    Box platform = rail;
    platform.y -= travel * (0.5f - 0.5f * std::cos(time * speed + offset));
    return platform;
}

bool validProgress(const Progress& p) {
    if (p.stage < 0 || p.stage >= LevelCount || p.previousMotes < 0 ||
        p.previousMotes > p.stage * 8 || p.deaths < 0 || p.deaths > 999999) return false;
    const auto& level = levelAt(p.stage);
    return (p.keys & ~maskFor(level.keys.size())) == 0 &&
           (p.motes & ~maskFor(level.motes.size())) == 0 &&
           (!p.checkpoint || p.stage < LevelCount - 1);
}

Game::Game(Progress start) : progress(validProgress(start) ? start : Progress{}), saved(progress) {
    shots.reserve(84);
    resetRoom();
}

int Game::stageMotes() const { return std::popcount(progress.motes); }
int Game::totalMotes() const { return progress.previousMotes + stageMotes(); }

void Game::resetRoom() {
    const Vec spawn = progress.checkpoint ? level().checkpoint : level().spawn;
    player = {};
    player.box = {spawn.x - PlayerWidth / 2, spawn.y - PlayerHeight, PlayerWidth, PlayerHeight};
    player.grounded = true;
    dragon = {};
    time = 0;
    camera = std::clamp(spawn.x - ViewWidth * 0.43f, 0.0f, level().width - ViewWidth);
    minions.clear();
    for (const auto& patrol : level().patrols) {
        const float x = patrol.left + (patrol.right - patrol.left) * (0.25f + 0.2f * std::sin(patrol.offset));
        minions.push_back({{x, patrol.floor - 35, 41, 35}, 2, 1, patrol.offset + 0.5f});
    }
    shots.clear();
    shake = 0;
    noticeTime = 0;
    banner = 3.4f;
}

void Game::reload() {
    saved.deaths = std::min(saved.deaths + 1, 999999);
    progress = saved;
    resetRoom();
    notify("Back at the last lantern");
}

bool Game::near(Vec point, float distance) const {
    return std::abs(center(player.box).x - point.x) < distance &&
           std::abs(player.box.y + player.box.h - point.y) < 47.0f;
}

void Game::notify(std::string_view text) {
    notice = text;
    noticeTime = 2.65f;
}

void Game::emit(Event event) { events |= 1u << static_cast<unsigned>(event); }

std::uint32_t Game::takeEvents() {
    const auto out = events;
    events = 0;
    return out;
}

void Game::hurt(int direction) {
    if (player.invulnerable > 0 || player.dashTime > 0) return;
    player.hp--;
    player.invulnerable = 1.0f;
    player.velocity = {direction * 275.0f, -305.0f};
    player.support = -1;
    player.grounded = false;
    player.climbing = false;
    player.coyote = 0;
    shake = 0.30f;
    emit(Event::Hurt);
}

void Game::movePlayer(const Input& input) {
    auto& p = player;
    const auto& room = level();
    p.invulnerable = std::max(0.0f, p.invulnerable - Tick);
    p.dashCooldown = std::max(0.0f, p.dashCooldown - Tick);
    p.dashTime = std::max(0.0f, p.dashTime - Tick);
    p.shotCooldown = std::max(0.0f, p.shotCooldown - Tick);
    p.coyote = p.grounded ? 0.10f : std::max(0.0f, p.coyote - Tick);
    p.jumpBuffer = input.jump ? 0.12f : std::max(0.0f, p.jumpBuffer - Tick);

    if (p.support >= 0) {
        const auto& lift = room.lifts[static_cast<std::size_t>(p.support)];
        p.box.y += lift.at(time).y - lift.at(time - Tick).y;
    }

    if (input.move != 0 && p.dashTime == 0) p.facing = input.move > 0 ? 1 : -1;
    if (input.dash && p.dashCooldown == 0) {
        p.climbing = false;
        p.dashTime = 0.155f;
        p.dashCooldown = 0.73f;
        shake = 0.14f;
        emit(Event::Dash);
    }

    const Box* ladder = nullptr;
    if (p.dashTime == 0 && (input.climb != 0 || p.climbing)) {
        for (const auto& candidate : room.ladders) {
            const float feet = p.box.y + p.box.h;
            const float reach = p.climbing ? 38.0f : 30.0f;
            if (std::abs(center(p.box).x - center(candidate).x) < reach &&
                feet >= candidate.y - 7 && feet <= candidate.y + candidate.h + 3) {
                ladder = &candidate;
                break;
            }
        }
    }
    p.climbing = ladder && std::abs(input.move) < 0.1f && !input.jump;
    if (p.climbing) {
        const float bottom = ladder->y + ladder->h;
        const float feet = std::clamp(p.box.y + p.box.h + input.climb * 214 * Tick, ladder->y, bottom);
        p.box.x = approach(p.box.x, center(*ladder).x - p.box.w / 2, 300 * Tick);
        p.box.y = feet - p.box.h;
        p.velocity = {};
        p.support = -1;
        p.airJump = true;
        p.grounded = feet == ladder->y || feet == bottom;
        p.climbing = !p.grounded;
    } else {
        if (p.dashTime > 0) {
            p.velocity = {655.0f * p.facing, 0};
        } else {
            const float drag = p.invulnerable > 0.89f ? 480.0f : 2600.0f;
            p.velocity.x = approach(p.velocity.x, input.move * 288.0f, drag * Tick);
            p.velocity.y = std::min(845.0f, p.velocity.y + 1590.0f * Tick);
        }

        if (p.dashTime <= 0 && p.jumpBuffer > 0 && (p.coyote > 0 || p.airJump)) {
            if (p.coyote <= 0) p.airJump = false;
            p.velocity.y = -590;
            p.jumpBuffer = p.coyote = 0;
            p.grounded = false;
            p.support = -1;
            emit(Event::Jump);
        }
        if (input.releaseJump && p.velocity.y < -290) p.velocity.y = -290;

        p.box.x = std::clamp(p.box.x + p.velocity.x * Tick, 0.0f, room.width - p.box.w);
        const float oldFeet = p.box.y + p.box.h;
        p.box.y += p.velocity.y * Tick;
        p.grounded = false;
        p.support = -1;

        float highest = p.box.y + p.box.h + 1;
        auto checkLanding = [&](Box floor, int support, float oldSurface) {
            if (above(p.box, floor) && oldFeet <= oldSurface + 2.1f &&
                p.box.y + p.box.h >= floor.y - 0.1f && floor.y < highest) {
                highest = floor.y;
                p.support = support;
                p.grounded = true;
            }
        };
        if (p.velocity.y >= 0) {
            for (auto floor : room.stone) checkLanding(floor, -1, floor.y);
            for (std::size_t i = 0; i < room.lifts.size(); ++i) {
                const Box lift = room.lifts[i].at(time);
                checkLanding(lift, static_cast<int>(i), std::max(lift.y, room.lifts[i].at(time - Tick).y));
            }
        }

        if (p.grounded) {
            p.box.y = highest - p.box.h;
            p.velocity.y = 0;
            p.airJump = true;
        }
    }

    if (input.fire && p.shotCooldown == 0) {
        const auto pos = center(p.box);
        shots.push_back({{pos.x + 19 * p.facing, pos.y + 1}, {700.0f * p.facing, 0}, 0.98f, 7, ShotKind::Spark});
        p.shotCooldown = 0.19f;
        emit(Event::Fire);
    }
}

float Game::sockPhase(const SockTrap& trap) const { return std::fmod(time + trap.offset, 3.65f); }

Box Game::sockBox(const SockTrap& trap) const {
    const float age = sockPhase(trap) - 1.72f;
    const float y = trap.top + 660 * age * age;
    if (age < 0 || y > trap.bottom) return {};
    return {trap.x - 13, y - 18, 27, 35};
}

float Game::beamPhase() const { return std::fmod(time + 1.3f, 3.2f); }

void Game::updateMinions() {
    const auto& patrols = level().patrols;
    for (std::size_t i = 0; i < minions.size(); ++i) {
        auto& enemy = minions[i];
        if (!enemy.hp) continue;
        const auto& route = patrols[i];
        enemy.box.x += enemy.facing * (route.shooter ? 61.0f : 93.0f) * Tick;
        if (enemy.box.x < route.left || enemy.box.x > route.right) {
            enemy.box.x = std::clamp(enemy.box.x, route.left, route.right);
            enemy.facing *= -1;
        }
        const float separation = center(player.box).x - center(enemy.box).x;
        if (overlaps(enemy.box, player.box)) {
            if (player.dashTime > 0) {
                enemy.hp = 0;
                emit(Event::Hit);
            } else {
                hurt(separation > 0 ? 1 : -1);
            }
        }
        if (route.shooter && enemy.hp) {
            enemy.timer -= Tick;
            if (enemy.timer <= 0 && std::abs(separation) < 510 && std::abs(player.box.y - enemy.box.y) < 108) {
                const float direction = separation >= 0 ? 1.0f : -1.0f;
                auto pos = center(enemy.box);
                pos.x += direction * 23;
                shots.push_back({pos, {255 * direction, 0}, 2.0f, 7, ShotKind::Spore});
                enemy.timer = 1.65f + route.offset * 0.3f;
            }
        }
    }
}

int Game::phase() const { return dragon.hp > 18 ? 0 : (dragon.hp > 9 ? 1 : 2); }

Box Game::dragonBody() const {
    const float y = 430.0f + std::sin(time * 2.15f) * (phase() == 2 ? 12 : 8);
    return {944, y, 165, 158};
}

Box Game::dragonCore() const {
    const Box body = dragonBody();
    return {body.x + 4, body.y + 29, 60, 57};
}

void Game::updateDragon() {
    if (progress.stage != LevelCount - 1 || dragon.hp <= 0) return;
    if (center(player.box).x < 230 && dragon.awake == 0) return;
    dragon.awake += Tick;
    dragon.flash = std::max(0.0f, dragon.flash - Tick);
    dragon.clock -= Tick;
    if (!dragon.warning && dragon.clock <= 0.73f) {
        constexpr std::array<Attack, 3> sequence{Attack::Fan, Attack::Wave, Attack::Rain};
        dragon.attack = sequence[static_cast<std::size_t>(phase() - dragon.sequence % (phase() + 1))];
        dragon.warning = true;
        emit(Event::Dragon);
    }
    if (dragon.clock <= 0) {
        const Vec origin{893, dragonBody().y + 29};
        const int frenzy = phase();
        if (dragon.attack == Attack::Fan) {
            const int count = frenzy ? 5 : 3;
            for (int i = 0; i < count; ++i) {
                const float slope = (i - (count - 1) / 2.0f) * 0.19f;
                shots.push_back({origin, {-333.0f - frenzy * 39, 62 + slope * 415}, 3.8f, 11, ShotKind::Ember});
            }
        } else if (dragon.attack == Attack::Wave) {
            shots.push_back({{936, 590}, {-410.0f - frenzy * 32, 0}, 2.7f, 17, ShotKind::Wave});
            if (frenzy == 2) shots.push_back({{1070, 590}, {-474, 0}, 2.7f, 16, ShotKind::Wave});
        } else {
            const float target = std::clamp(center(player.box).x, 163.0f, 1050.0f);
            for (int i = -2; i <= 2; ++i) {
                shots.push_back({{target + i * 63, 210.0f - std::abs(i) * 44.0f}, {-25, 365}, 1.8f, 11, ShotKind::Ember});
            }
        }
        dragon.warning = false;
        dragon.sequence++;
        dragon.clock = 2.55f - frenzy * 0.37f;
        shake = 0.16f;
    }
    const auto body = dragonBody();
    if (overlaps({body.x + 64, body.y + 58, body.w - 64, body.h - 66}, player.box)) {
        hurt(center(player.box).x < center(body).x ? -1 : 1);
    }
}

void Game::updateShots() {
    for (auto& shot : shots) {
        shot.pos.x += shot.velocity.x * Tick;
        shot.pos.y += shot.velocity.y * Tick;
        shot.life -= Tick;
        if (shot.life <= 0 || shot.pos.x < -25 || shot.pos.x > level().width + 25 || shot.pos.y > 760) {
            shot.life = 0;
            continue;
        }
        const Box box = shotBox(shot);
        const auto& solid = level().stone;
        const bool blocked = (shot.kind == ShotKind::Spark || shot.kind == ShotKind::Spore) &&
            std::any_of(solid.begin(), solid.end(), [box](Box stone) { return overlaps(box, stone); });
        if (blocked) {
            shot.life = 0;
            continue;
        }
        if (shot.kind == ShotKind::Spark) {
            for (auto& enemy : minions) {
                if (enemy.hp && overlaps(box, enemy.box)) {
                    --enemy.hp;
                    shot.life = 0;
                    emit(Event::Hit);
                    break;
                }
            }
            if (shot.life > 0 && progress.stage == LevelCount - 1 && dragon.hp > 0 && overlaps(box, dragonCore())) {
                const int oldPhase = phase();
                --dragon.hp;
                dragon.flash = 0.14f;
                shot.life = 0;
                emit(Event::Hit);
                if (dragon.hp == 0) {
                    shake = 0.55f;
                    notify("The last door is open");
                    emit(Event::Key);
                } else if (phase() != oldPhase) {
                    shake = 0.35f;
                    dragon.sequence = 0;
                    dragon.clock = std::min(dragon.clock, 1.15f);
                    dragon.warning = false;
                    notify(phase() == 1 ? "The Keeper stirs the floor" : "The Keeper calls down cinders");
                }
            }
        } else if (overlaps(box, player.box)) {
            hurt(shot.velocity.x < 0 ? -1 : 1);
            shot.life = 0;
        }
    }
    if (progress.stage == LevelCount - 1 && dragon.hp == 0) {
        std::erase_if(shots, [](const Shot& shot) { return shot.kind != ShotKind::Spark; });
    }
    std::erase_if(shots, [](const Shot& shot) { return shot.life <= 0; });
}

void Game::interact(const Input& input) {
    const auto& room = level();
    for (std::size_t i = 0; i < room.keys.size(); ++i) {
        const unsigned bit = 1u << i;
        if (!(progress.keys & bit) && collectAt(player.box, room.keys[i])) {
            progress.keys |= bit;
            emit(Event::Key);
            notify(progress.keys == AllKeys ? "Moon key complete. Find the door." : "Moon key shard found");
        }
    }
    for (std::size_t i = 0; i < room.motes.size(); ++i) {
        const unsigned bit = 1u << i;
        if (!(progress.motes & bit) && collectAt(player.box, room.motes[i])) {
            progress.motes |= bit;
            emit(Event::Collect);
        }
    }
    if (!progress.checkpoint && progress.stage < LevelCount - 1 && near(room.checkpoint, 33)) {
        progress.checkpoint = true;
        saved = progress;
        player.hp = MaxHealth;
        emit(Event::Checkpoint);
        notify("Lantern lit. Checkpoint saved.");
    }
    if (!input.interact) return;

    if (near(room.exit)) {
        if (progress.stage == LevelCount - 1) {
            if (dragon.hp) {
                notify("The Keeper still holds the door");
            } else {
                won = true;
                emit(Event::Victory);
            }
        } else if (progress.keys == AllKeys) {
            progress = {progress.stage + 1, false, 0, 0, totalMotes(), progress.deaths};
            saved = progress;
            resetRoom();
            emit(Event::Portal);
        } else {
            notify("Find all three moon key shards");
        }
        return;
    }

    if (room.portals.size() == 2) {
        for (std::size_t i = 0; i < room.portals.size(); ++i) {
            if (!near(room.portals[i], 36)) continue;
            const Vec dest = room.portals[1 - i];
            player.box.x = dest.x - player.box.w / 2;
            player.box.y = dest.y - player.box.h;
            player.velocity = {};
            player.dashTime = 0;
            player.grounded = true;
            player.climbing = false;
            player.support = -1;
            player.airJump = true;
            shake = 0.25f;
            emit(Event::Portal);
            return;
        }
    }
}

void Game::update(const Input& input) {
    if (won) return;
    if (input.restart) {
        reload();
        return;
    }
    time += Tick;
    banner = std::max(0.0f, banner - Tick);
    shake = std::max(0.0f, shake - Tick);
    noticeTime = std::max(0.0f, noticeTime - Tick);
    movePlayer(input);

    for (const Box spike : level().spikes) {
        if (overlaps(player.box, spike)) hurt(center(player.box).x < center(spike).x ? -1 : 1);
    }
    for (const auto& trap : level().socks) {
        const auto box = sockBox(trap);
        if (box.w && overlaps(box, player.box)) hurt(center(player.box).x < trap.x ? -1 : 1);
    }
    if (progress.stage == 1 && beamPhase() > 2.14f && overlaps(player.box, Beam)) {
        hurt(center(player.box).x < center(Beam).x ? -1 : 1);
    }

    updateMinions();
    updateDragon();
    updateShots();
    if (player.hp <= 0 || player.box.y > 775) {
        emit(Event::Hurt);
        reload();
        return;
    }
    interact(input);
    const float goal = std::clamp(center(player.box).x - ViewWidth * 0.43f, 0.0f, level().width - ViewWidth);
    camera += (goal - camera) * 7.7f * Tick;
}

} // namespace boo
