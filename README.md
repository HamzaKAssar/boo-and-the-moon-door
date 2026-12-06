# Boo and the Moon Door

Boo is a lantern courier stranded on the wrong side of the Moon Door. Jump across the glass ruins, ride the brass lifts, and carry a little light into the Cinder Keeper’s chamber.

![Boo and the Moon Door title screen](docs/title.png)

A C++20 and raylib remaster of a CS102 console adventure. Three chapters take Boo from the **Moonlit Conservatory**, through the **Laundry Works**, to a fight with the **Cinder Keeper**.

## Play on Windows

Extract the Windows x64 ZIP and run `boo_moon_door.exe`. Keep the `assets` folder beside the executable. Windows builds are also available as workflow artifacts after a successful GitHub Actions run.

Collect three moon key shards to open each of the first two chapter doors. Walk past checkpoint lanterns to light them and restore your health. The 21 gold motes are optional. In the final chamber, line up lantern sparks with the glowing heart and look for the wind-up before each attack.

| Action | Keys |
| --- | --- |
| Move | A / D or Left / Right |
| Climb | W / S or Up / Down |
| Jump, then jump again in midair | Space or Z |
| Dash | Left Shift or X |
| Cast lantern sparks | F or C. Hold to keep casting |
| Use a door | E or Up |
| Pause or go back | Escape or P |
| Return to checkpoint | R |
| Toggle fullscreen | F11 |
| Menus | Up / Down, then Enter |

Choose **Continue** to resume at the last lit lantern or chapter entrance. Progress collected since that checkpoint can be recovered by exploring again. Volume and screen shake are adjustable in Settings. The game saves in `%LOCALAPPDATA%/BooMoonDoor/profile.txt` on Windows and `$XDG_DATA_HOME/boo-moon-door/profile.txt` (or `~/.local/share/boo-moon-door/profile.txt`) on macOS and Linux.

## Build from source

Requires CMake 3.24 or later, a C++20 toolchain, and an internet connection for the first configure. CMake downloads a pinned [raylib 5.5](https://github.com/raysan5/raylib/releases/tag/5.5) archive and verifies its SHA-256 hash. Windows can use Visual Studio 2022 or later with the Desktop development with C++ workload. macOS can use the Xcode Command Line Tools. On Ubuntu, install the desktop development libraries before configuring.

```sh
sudo apt-get install libasound2-dev libx11-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev libgl1-mesa-dev libwayland-dev libxkbcommon-dev
```

From the repository root, run the following. On Windows with Visual Studio, the executable and copied assets are under `build/Release`. With a single-configuration generator, they are under `build`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix dist --component BooGame
```

For an offline configure, extract the pinned raylib source archive and pass `-DFETCHCONTENT_SOURCE_DIR_RAYLIB=/path/to/raylib-5.5`. The game binary and runtime assets install together in `dist`.

## From the CS102 original

The original Windows console game scrolled across a 41 × 1,560 character array. The remaster keeps its double jump, projectile combat, ladders, elevator, spikes, falling socks, collectibles, paired doors, and dragon. Boo’s lantern-courier design and the Moon Door setting were created for this version.

![The Moonlit Conservatory and the Cinder Keeper](docs/gameplay.png)

- `src/game.cpp` runs movement, collision, enemies, and checkpoints at a fixed 120 Hz. `src/levels.cpp` defines the maps and encounters.
- `src/render.cpp` and `src/interface.cpp` draw the world and menus. `src/main.cpp` handles controls and the application loop.
- `tests/game_tests.cpp` exercises movement and checkpoint rules and plays through all three chapters using game inputs.
- `tools/compose.py` regenerates the original score using Python’s standard library.

See [third-party notices](THIRD_PARTY_NOTICES.md) for the artwork, fonts, and engine credits.
