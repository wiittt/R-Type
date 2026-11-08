# Blast Grid: the second game on the engine

Blast Grid is a small online top-down arena game built on the same engine as the Smash game. It exists to show that the engine is generic: it includes nothing from the Smash code (`components/`, `game/`, `protocol/`, `server/`), only `engine/` and its own `blastgrid/` headers.

Where the Smash game is a side view with physics (gravity, jumps, knockback), Blast Grid is a strict grid with no physics at all. It shows the other side of the engine: a grid state shared by every client, precise timers (bomb fuses, flames) and chain reactions.

Code: [game2/](../../game2/). Protocol: [Blast Grid protocol](Protocol.md).

## Build and run

`game2/` is built with the rest of the project (`BUILD_GAME2` option, `ON` by default):

```sh
./build.sh
./blastgrid_server [port] [arenas directory]   # 4243 and game2/arenas by default
./blastgrid_client [host] [port] [config.json] # 127.0.0.1, 4243 and game2/config/client.json by default
```

Run both from the root of the repository: the arenas, the client config and the assets are found from there. The client is only built when SFML is available (`BUILD_CLIENT`).

The server stops with an error (exit code 84) if an arena file is invalid, and names the file and the problem.

## Rules

- 2 to 4 players, each in a corner of a grid of walls and crates. Players move from tile to tile, and cannot walk through walls, crates or bombs.
- A player drops a bomb on its tile. After 2.5 s it explodes in a cross, as far as the player's fire range.
- A flame stops at a wall. It destroys the first crate it reaches and stops there. It sets off the first bomb it reaches, in the same tick (chain reaction), and stops there.
- A player on a burning tile is out of the round. Flames last 0.5 s.
- A destroyed crate leaves a power-up 30 % of the time. Walking on it picks it up:

| Power-up | Effect | Start | Max |
| --- | --- | --- | --- |
| Bomb up | One more bomb at the same time | 1 | 6 |
| Fire up | One more tile of fire range | 2 | 8 |
| Speed up | One more tile per second | 4 | 8 |

- The last player standing wins the round. If the last players are caught in the same tick, nobody wins it.
- The first player to win 3 rounds wins the match. Power-ups are lost at the end of each round.

### Match flow

```
WAITING ──► COUNTDOWN ──► PLAYING ──► ROUND_OVER ──► COUNTDOWN (next round) ...
                                           │
                                           └──► MATCH_OVER ──► WAITING
```

| Phase | What happens | Ends when |
| --- | --- | --- |
| WAITING | The first arena without crates: players can walk around. No bombs | At least 2 players are in the room and all of them sent PLAYER_READY |
| COUNTDOWN | The arena of the round is built with random crates, players are back on their spawns with the start stats. The world is frozen | After 3 s |
| PLAYING | The rules above apply | 1 player or none is left (ROUND_OVER) |
| ROUND_OVER | `winner` holds the round winner. The world is frozen | After 3 s: MATCH_OVER if a player has 3 wins or fewer than 2 players are left, else the next round |
| MATCH_OVER | `winner` holds the match winner, `0xFF` for a draw | After 5 s: back to WAITING, wins reset, nobody ready |

Nobody can join a room once it left WAITING. Each round uses the next arena, in file name order.

## What comes from the engine

| Need | Engine piece |
| --- | --- |
| Players, bombs and flames | ECS `registry`, `sparse_array`, `zipper` |
| The grid itself | An ECS resource (`set_resource<board>`), read by the server code |
| Flames that disappear after 0.5 s | `lifetime_system`: flames have a `lifetime` |
| 60 ticks per second | `fixed_timestep` |
| UDP, packets, sequence numbers | `NetworkServer`, `Packet`, `isNewerSequence` |
| Lobby, several games at once | `RoomManager<BlastRoomRules>` (see [Rooms](../Server/RoomManager.md)) |

No physics system is registered: the movement is on the grid, not physics.

## What the game adds

| File | Contents |
| --- | --- |
| [Components.hpp](../../game2/include/blastgrid/Components.hpp) | `cell` (column, row), `board` (the grid, as a resource), `mover` (from a tile to the next one), `fuse` (time left, range, owner), `flame` |
| [Systems.cpp](../../game2/src/game/Systems.cpp) | `mover_system` (moves a player toward its next tile), `fuse_system` (counts the fuses down), and the engine's `lifetime_system` |
| [Arena.cpp](../../game2/src/game/Arena.cpp) | Reads and checks the JSON arenas |
| [BlastServer](../../game2/src/server/) | One game: players, inputs, bombs, explosions and chain reactions, power-ups, rounds, snapshot |
| [BlastRoomRules.hpp](../../game2/include/blastgrid/BlastRoomRules.hpp) | What `RoomManager` needs: opcodes, 4 players per room, join only while WAITING |
| [Protocol](../../game2/include/blastgrid/Protocol.hpp) | Opcodes, snapshot (with the grid) and room list encoding |

Order in one tick: the inputs (start a move, drop a bomb), the systems (`mover_system`, `fuse_system`, `lifetime_system`), the explosions (repeated until no fuse is at 0, which is how a chain reaction resolves in a single tick), the power-ups picked up, then the players caught by a flame.

The values (times, chances, start and max stats) are constants in [BlastServer.hpp](../../game2/include/blastgrid/BlastServer.hpp).

## Arenas

Arenas are JSON files in `game2/arenas/`. Adding an arena is adding a file: no code to change, no rebuild.

```json
{
    "name": "Courtyard",
    "crate_chance": 0.7,
    "rows": [
        "###############",
        "#1.?????????.2#",
        "#.#?#?#?#?#?#.#",
        "...",
        "#3.?????????.4#",
        "###############"
    ]
}
```

| Character | Tile |
| --- | --- |
| `#` | Wall |
| `.` | Floor, always free |
| `?` | A crate, with the chance `crate_chance` (0 to 1, 0.7 by default), else floor. Drawn again each round |
| `1` to `4` | The spawn of that player, on floor |

The loader refuses an unknown key, rows of different lengths, another character, an arena smaller than 5x5 or bigger than 31x17, a border that is not all walls, and a spawn missing or written twice.

Leave the tiles next to each spawn as `.`: a player needs a free tile out of its own bomb's cross to survive its first bomb.

## Client

The client only displays and sends inputs: all the logic runs on the server. Code: [BlastClient.hpp](../../game2/include/blastgrid/client/BlastClient.hpp), [game2/src/client/](../../game2/src/client/).

| Key | Action |
| --- | --- |
| Arrows | Move |
| Space | Drop a bomb |
| Enter | Ready (in the waiting room) |
| Escape | Quit |

The keys can be changed in the config file (`input_bindings`). The engine's config only knows the Smash action names, so Blast Grid reads `jump` as up and `attack` as the bomb key. A key is a letter (`"Q"`), or `Left`, `Right`, `Up`, `Down`, `Space`, `Enter`, `LShift`, `RShift`, `LControl`, `RControl`.

What it does:

1. Connects and finds a room by itself: it joins the first room that is waiting and not full, or creates one.
2. Every frame, sends PLAYER_INPUT with the keys held, reads the received packets and draws the newest SNAPSHOT. A late snapshot is ignored, using its sequence number.
3. If nothing comes from the server for 3 s, it shows "Connection lost" and looks for a room again.

What it reuses:

| Need | Reused from |
| --- | --- |
| UDP, packets, sequence numbers | Engine: `NetworkClient`, `Packet`, `isNewerSequence` |
| Messages | The game's [protocol](Protocol.md), shared with the server |
| What to draw | Engine ECS: every grid tile and every SNAPSHOT entity is mirrored in a client-side `registry` (`position`, `previous_position`, `sprite`) |
| Smooth movement and draw order | Engine: `build_draw_list` interpolates between the last two snapshots and sorts by layer (floor, power-ups, bombs, players) |
| Framing the grid | Engine: `target_camera` / `update_camera` |
| Keys, camera settings, textures | Engine: `config_loader` and `asset_table`, from [client.json](../../game2/config/client.json) |
| FPS counter | Engine: `metrics` and `scoped_timer` |
| Character sprites, sounds, font | The Smash assets: `assets/sprites/perso_1` to `perso_4` (one per slot), `assets/sounds`, `assets/fonts` |

Tiles, bombs and power-ups have no texture yet: they are drawn as colored rectangles. A bomb flashes red in its last 0.8 s.

Sounds come from what changes between two snapshots: a bomb dropped, a blast, a player out, a power-up picked up. The music loops in the background. A missing sound, font or texture is not an error: it is just skipped.
