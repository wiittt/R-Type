# R-Type

<!-- TODO: replace the title, add a screenshot or a GIF of a match here. -->

A 2D platform fighter in the spirit of Smash Bros, built on a custom C++ game engine
(ECS, physics, config, asset table, profiler). Up to 4 players fight on a stage with an
authoritative multithreaded server and an SFML client over a binary UDP protocol.

Epitech project B-CPP-500 (R-Type: "a game engine that roars"), final delivery.

## Features

- **Game**: damage in percent, knockback that grows with damage, ejection out of the arena,
  lives or timer mode, rounds with a winner, basic attack, ranged special attack, shield,
  one-way platforms (drop through with "down"), falling rocks.
- **Items**: heal, speed and jump powerups, and a throwable bomb (bounces, explodes on contact).
  Defined in `config/items.json`.
- **Engine**: ECS, physics and collisions, dynamic camera, asset table, profiler,
  JSON configuration. See [Architecture](#architecture).
- **Accessibility**: remappable keys, colorblind mode, volume settings (menu with `P`).

## Requirements

- Linux (required) or Windows
- A C++20 compiler (GCC or Clang), CMake 3.20 or newer
- [Conan](https://conan.io/) 2 (dependencies: SFML, Asio, nlohmann_json)

## Build

```sh
# Linux
./build.sh

# Windows
build.bat
```

<!-- TODO: confirm that build.sh / build.bat build both binaries, and describe their options if any. -->

Manual build (same result):

```sh
conan install . --output-folder=build --build=missing -s build_type=Release -s compiler.cppstd=20
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

| CMake option | Default | Role |
| --- | --- | --- |
| `BUILD_SERVER` | ON | build `r-type_server` |
| `BUILD_CLIENT` | ON | build `r-type_client` (needs SFML) |
| `BUILD_TESTS` | OFF | build the tests |
| `SANITIZERS` | OFF | AddressSanitizer and UBSan on the tests |

The binaries `r-type_server` and `r-type_client` are produced at the root of the repository.
`./clean.sh` removes the build files.

## Run

Start the server, then one client per player (4 players maximum):

```sh
./r-type_server [port] [rules.json] [items.json]   # defaults: 4242, config/rules.json, config/items.json
./r-type_client [host] [port]                      # defaults: 127.0.0.1, 4242
```

Run both from the root of the repository: they read `config/` and `assets/` with relative paths.
Without `config/rules.json` the server uses default rules; without `config/items.json` there are no items.
`./r-type_server --help` shows the usage.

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
| `config/rules.json` | server | `gravity`, `mode` (`lives` or `timer`), `lives`, `time_limit` |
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
./build_test.sh                # Release build, then runs every test
./build_test.sh --sanitize     # Debug build with AddressSanitizer and UBSan
./build_test.sh --clean        # removes build/ first (other options: --debug, --with-client)
```

The script installs the Conan dependencies, configures CMake with the Conan toolchain, builds and runs CTest.
By hand, with the **same build type** for Conan and CMake (a missing `CMAKE_BUILD_TYPE` makes the configuration fail):

```sh
conan install . --output-folder=build --build=missing -s build_type=Release -s compiler.cppstd=20
cmake -B build -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTS=ON -DBUILD_CLIENT=OFF
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Tests have no window and use numeric values as specification.

## Documentation

- [Engine architecture](docs/Engine/architecture.md)
- [Camera](docs/Engine/camera.md), [Assets](docs/Engine/assets.md), [Metrics](docs/Engine/metrics.md)
- [Items](docs/Game/items.md)
- Protocol, network and technical study: `docs/Protocol`, `docs/Network`, `docs/Technical`

## Contributing

Branches per feature, pull requests reviewed by a teammate, English commit messages,
milestones tagged. CI builds on Linux and Windows and runs the tests.

## Authors

- Alaric Fiou: Engine
- Gabriel Witkiewicz: Server
- Robin Wipff: Server
- Romain Bourreau: Client
