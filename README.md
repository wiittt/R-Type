# R-Type

![Aperçu du jeu](docs/images/gameplay.png)

A 2D platform fighter in the spirit of Smash Bros, built on a custom C++ game engine
(ECS, physics, config, asset table, profiler). Up to 4 players fight on a stage with an
authoritative multithreaded server and an SFML client over a binary UDP protocol.

Epitech project B-CPP-500 (R-Type: "a game engine that roars"), final delivery.

## Features

- **Game**: damage in percent, knockback that grows with damage, ejection out of the arena,
  lives or timer mode, rounds with a winner, basic attack, ranged special attack, shield,
  one-way platforms (drop through with "down"), falling rocks, two arenas (`arena` in `config/rules.json`).
- **Items**: heal, speed and jump powerups, and a throwable bomb (bounces, explodes on contact).
  Defined in `config/items.json`.
- **Engine**: ECS, physics and collisions, dynamic camera, asset table, profiler,
  JSON configuration. See [Architecture](#architecture).
- **Accessibility**: remappable keys, colorblind mode, volume settings (menu with `P`).

## Requirements

| | Linux | Windows |
| --- | --- | --- |
| Compiler | GCC or Clang with C++20 (tested with GCC 13) | Visual Studio 2022 or newer, workload "Desktop development with C++" (tested with Visual Studio 2026) |
| CMake | 3.17 or newer | the one installed with Visual Studio |
| [Conan](https://conan.io/) 2 | `pipx install conan` or `pip install conan` | install [Python](https://www.python.org/), then `pip install conan` |

Conan installs the dependencies: SFML, Asio and nlohmann_json. The first build takes several minutes,
because Conan builds the ones it cannot download (SFML and its audio and font libraries).

On Linux, Conan also installs the system libraries SFML needs (X11, OpenGL, udev) with the package
manager, so `build.sh` may ask for your `sudo` password the first time.

## Build

```sh
./build.sh    # Linux
build.bat     # Windows, from a "Developer Command Prompt for VS" (it puts CMake on the PATH)
```

Both scripts build `r-type_server` and `r-type_client` in Release and take no option. They create the
default Conan profile if there is none, install the dependencies in `build/`, configure CMake with the
Conan toolchain and build.

Manual build (same result):

```sh
conan install . --output-folder=build --build=missing -s build_type=Release -s compiler.cppstd=20
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build -j --config Release
```

- Keep `-s compiler.cppstd=20`: the default Conan profile of Visual Studio uses C++14, and SFML 3 refuses it.
- Linux: give Conan and CMake the **same build type**. Without `-DCMAKE_BUILD_TYPE` the configuration fails.
- Windows: Visual Studio ignores `CMAKE_BUILD_TYPE`. The build type comes from `--config Release`.

| CMake option | Default | Role |
| --- | --- | --- |
| `BUILD_SERVER` | ON | build `r-type_server` |
| `BUILD_CLIENT` | ON | build `r-type_client` (needs SFML) |
| `BUILD_TESTS` | OFF | build the tests |
| `SANITIZERS` | OFF | AddressSanitizer and UBSan on the tests (GCC and Clang only) |

The binaries `r-type_server` and `r-type_client` (`.exe` on Windows) are produced at the root of the repository.
`./clean.sh` removes `build/` and the binaries.

## Run

Start the server, then one client per player (4 players maximum):

```sh
./r-type_server [port] [rules.json] [items.json]   # defaults: 4242, config/rules.json, config/items.json
./r-type_client [host] [port]                      # defaults: 127.0.0.1, 4242
```

Run both from the root of the repository: they read `config/` and `assets/` with relative paths.
Without `config/rules.json` the server uses default rules; without `config/items.json` there are no items.
`./r-type_server --help` shows the usage.

On Windows, run `r-type_server.exe` and `r-type_client.exe` the same way, from the root. The first time the
server starts, Windows may ask to let it through the firewall: allow it so that other computers can join.

## How to play

Pick a character, then you join a room and the match starts when all players are ready.
Get the others out of the arena: the more damage a player has, the further he is sent.

| Action | Default key |
| --- | --- |
| Move | Left / Right |
| Jump | Up |
| Drop through a platform | Down |
| Attack (throws the held bomb if any) | W |
| Special attack (projectile) | X |
| Shield | C |
| Settings menu (keys, volumes, colorblind) / pause | P |
| Quit | Escape |

Keys can be changed in the settings menu, or with `input_bindings` in `config/engine.json`.

## Configuration

All game and engine data is in JSON. A wrong key, type or value stops the program with a message
naming the key.

| File | Read by | Content |
| --- | --- | --- |
| `config/engine.json` | client | `physics`, `camera`, `input_bindings`, `assets` (texture names, ids and paths) |
| `config/rules.json` | server | `gravity`, `mode` (`lives` or `timer`), `lives`, `time_limit`, `arena` (`classic` or `twin`) |
| `config/items.json` | server | item spawn settings and item definitions (powerups, bomb) |

Details: [camera](docs/Engine/camera.md), [assets](docs/Engine/assets.md), [items](docs/Game/items.md).

## Architecture

```txt
include/ src/
  engine/   generic engine (never depends on the game)
    ecs, math, physics, config, render (draw list, camera), assets, metrics, network
  game/     Smash rules on top of the engine (systems, items, rules)
  protocol/ binary UDP protocol shared by client and server
  server/   authoritative server (rooms, combat, rocks, items)
  client/   SFML client (input, HUD, audio, menus)
tests/      one executable per test, run by CTest
docs/       documentation (Engine, Game, Network, Protocol, Server, Client, Technical)
```

The rule is that the game depends on the engine and never the reverse. The server owns the game
state; the client only displays what it receives (no prediction), with positions smoothed between
two snapshots. Network calls go through the engine (`engine_network`, Asio).

## Tests

```sh
./build_tests.sh                # Release build without the client, then runs every test
./build_tests.sh --sanitize     # Debug build with AddressSanitizer and UBSan
./build_tests.sh --clean        # removes build/ first (other options: --debug, --with-client)
```

The script (Linux only) installs the Conan dependencies, configures CMake with the Conan toolchain,
builds and runs CTest. It uses the same `build/` folder as `build.sh`.

By hand, on Linux or Windows:

```sh
conan install . --output-folder=build --build=missing -s build_type=Release -s compiler.cppstd=20
cmake -B build -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTS=ON -DBUILD_CLIENT=OFF
cmake --build build -j --config Release
ctest --test-dir build -C Release --output-on-failure
```

On Windows, write the `cmake -B build ...` command on one line (the `\` only works in a Linux shell).

Tests have no window and use numeric values as specification.

## Documentation

- [Engine architecture](docs/Engine/Architecture.md)
- [Camera](docs/Engine/Camera.md), [Assets](docs/Engine/Assets.md), [Metrics](docs/Engine/Metrics.md)
- [Items](docs/Game/Items.md)
- Protocol, network and technical study: `docs/Protocol`, `docs/Network`, `docs/Technical`

## Contributing

Branches per feature, pull requests reviewed by a teammate, English commit messages,
milestones tagged. On every push and pull request to `dev` and `main`, the CI (GitHub Actions) runs
`build.sh` on Linux and checks that both binaries exist.

## Authors

## Équipe

- **Alaric Fiou** (Engine) : <alaric.fiou@epitech.eu>
- **Gabriel Witkiewicz** (Server) : <gabriel.witkiewicz@epitech.eu>
- **Robin Wipff** (Server) : <robin.wipff@epitech.eu>
- **Romain Bourreau** (Client) : <romain.bourreau@epitech.eu>