#include "game.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace boo;

namespace {

struct Journey {
    Game game;

    void check(bool condition, const char* message) const {
        if (condition) return;
        std::cerr << message << "  chapter=" << game.progress.stage + 1
                  << " x=" << center(game.player.box).x << " feet=" << game.player.box.y + game.player.box.h
                  << " keys=" << game.progress.keys << " health=" << game.player.hp
                  << " returns=" << game.progress.deaths << '\n';
        std::exit(1);
    }

    static float direction(float distance) {
        return std::abs(distance) < 3.8f ? 0.0f : (distance > 0 ? 1.0f : -1.0f);
    }

    void step(Input input = {}) { game.update(input); }

    void wait(float seconds, Input held = {}) {
        for (int tick = 0; tick < static_cast<int>(seconds / Tick); ++tick) step(held);
    }

    void moveTo(float target) {
        for (int tick = 0; tick < 420; ++tick) {
            const float move = direction(target - center(game.player.box).x);
            step({.move = move, .fire = true});
            if (!move && game.player.grounded && std::abs(game.player.velocity.x) < 28) return;
        }
        check(false, "Could not walk to destination");
    }

    void jumpTo(float target, int doubleJump = -1, int dash = -1) {
        for (int tick = 0; tick < 280; ++tick) {
            const float move = direction(target - center(game.player.box).x);
            step({.move = move, .jump = tick == 0 || tick == doubleJump,
                  .dash = tick == dash, .fire = true});
            if (tick > 27 && !move && game.player.grounded && std::abs(game.player.velocity.x) < 28) return;
        }
        check(false, "Could not land at jump destination");
    }

    void useDoor() { step({.interact = true}); }
};

void verifyRules() {
    Journey run;
    const auto start = run.game.player.box;
    run.step({.jump = true});
    run.wait(0.32f);
    run.check(run.game.player.box.y < start.y - 95, "The first jump should clear a low ledge");
    run.step({.jump = true});
    run.wait(0.32f);
    run.check(run.game.player.box.y < start.y - 190, "A second jump should extend airtime and height");
    run.check(!run.game.player.airJump, "A third jump should be unavailable in midair");
    run.wait(1.1f);
    run.check(run.game.player.grounded && run.game.player.airJump, "Landing should reset the double jump");

    const float x = run.game.player.box.x;
    run.step({.move = 1, .dash = true});
    run.wait(0.11f, {.move = 1});
    run.check(run.game.player.box.x > x + 69 && run.game.player.dashCooldown > 0, "Dash should grant a burst with a cooldown");
    run.step({.restart = true});
    run.check(run.game.progress.deaths == 1 && run.game.player.box.x == start.x, "Restart should restore the current checkpoint");
    run.check(!validProgress({.stage = 19}) && !validProgress({.stage = 2, .keys = 1}), "Invalid saves should be rejected");

    Journey exit;
    exit.game.player.box = {2277,564,28,48};
    exit.useDoor();
    exit.check(exit.game.progress.stage == 0 && exit.game.notice == "Find all three moon key shards",
               "The chapter door should require all its keys");
}

void conservatory(Journey& run) {
    run.moveTo(226);
    run.jumpTo(323);
    run.check(run.game.progress.keys == 1, "Reach the first shard");
    run.moveTo(382);
    run.jumpTo(686, 37, 73);
    run.moveTo(771);
    run.wait(0.85f, {.climb = -1});
    run.moveTo(819);
    run.check((run.game.progress.keys & 2) != 0, "Climb to the second shard");
    run.moveTo(1028);
    run.check(run.game.progress.checkpoint && run.game.saved.keys == 3, "Light the chapter checkpoint");
    run.step({.restart = true});
    run.check(run.game.progress.keys == 3 && run.game.progress.deaths == 1, "Retain checkpoint shards after returning");

    run.moveTo(1068);
    run.jumpTo(1210);
    run.jumpTo(1511, 39, 72);
    run.check(run.game.progress.keys == AllKeys, "Cross the gap and collect the last shard");
    run.moveTo(1690);
    run.useDoor();
    run.wait(0.15f);
    run.check(run.game.player.box.y < 450, "The waydoor should reach the upper balcony");
    run.useDoor();
    run.moveTo(1832);
    run.jumpTo(2091, 38, 66);
    run.jumpTo(2201, 33);
    run.moveTo(2291);
    run.useDoor();
    run.check(run.game.progress.stage == 1 && run.game.saved.stage == 1, "Enter the Laundry Works");
}

void laundry(Journey& run) {
    run.moveTo(278);
    run.jumpTo(377);
    run.jumpTo(551, 35);
    run.check(run.game.player.support >= 0, "Board the laundry lift");
    const float feet = run.game.player.box.y + run.game.player.box.h;
    run.wait(0.43f);
    run.check(std::abs(run.game.player.box.y + run.game.player.box.h - feet) > 10, "A passenger should travel with the lift");
    run.jumpTo(770, 39);
    run.check((run.game.progress.keys & 1) != 0, "Collect the shard by the lift");
    run.moveTo(1047);
    run.check(run.game.progress.checkpoint, "Light the laundry checkpoint");
    run.moveTo(1067);
    run.jumpTo(1310, 38, 65);
    run.jumpTo(1464, 35);
    run.check((run.game.progress.keys & 2) != 0, "Collect the shard over the sock chute");
    run.moveTo(1687);
    run.jumpTo(2050, 37, 68);
    run.check(run.game.progress.keys == AllKeys, "Collect the last laundry shard");
    run.moveTo(2082);
    run.jumpTo(2300, 37, 66);
    run.moveTo(2404);
    run.useDoor();
    run.check(run.game.progress.stage == 2, "Enter the Cinder Crown");
}

void cinderCrown(Journey& run) {
    run.moveTo(215);
    run.jumpTo(314);
    run.jumpTo(475, 37);
    run.jumpTo(647, 37);
    run.step({.move = 1, .fire = true});
    run.wait(8.0f, {.fire = true});
    run.check(run.game.dragon.hp == 0, "Defeat all three dragon phases with lantern sparks");
    run.moveTo(1190);
    run.useDoor();
    run.check(run.game.won, "Open the Moon Door");
}

} // namespace

int main() {
    verifyRules();
    Journey run;
    conservatory(run);
    laundry(run);
    cinderCrown(run);
    std::cout << "Boo reached the Moon Door through all three chapters. "
              << run.game.totalMotes() << " motes found.\n";
}
