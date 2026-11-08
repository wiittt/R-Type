# Client

The client is the game window. It sends what the player presses to the server, receives the state of the room 60 times per second and draws it. It never decides anything about the game: damage, KOs, collisions and the winner all come from the server.

For the messages, see [Protocol](../Protocol/Protocol.md). For the socket layer, see [Engine network](../Network/Network.md). For the drawing, see [Renderer](../Engine/Renderer.md).

Code: [include/client/](../../include/client/), [src/client/](../../src/client/)

## Starting the client

```sh
./r-type_client                     # 127.0.0.1, port 4242
./r-type_client 10.0.0.12           # another host
./r-type_client 10.0.0.12 4243      # another host and port
```

- The port must be a whole number from 1 to 65535: `70000`, `42abc` or `-1` are refused with exit code 1 and the usage.
- Run it from the root of the repository: every path below is relative to it.

| File | Needed | Without it |
| --- | --- | --- |
| `assets/fonts/DejaVuSans.ttf` | Yes | The client stops with exit code 1 |
| `config/engine.json` | No | Default config, every texture is a colored rectangle |
| `config/items.json` | No | Items and bombs are rectangles |
| `assets/sounds/*.ogg` | No | That sound is not played |
| A texture of the asset table | No | That object is drawn as a rectangle, an error names the file |

The client never stops because of a missing asset: it prints what is missing and draws a rectangle instead.

## Files

| File | Contents |
| --- | --- |
| [client.cpp](../../src/client/client.cpp) | `main`: the window, the game loop, the connection and the packets |
| [ClientMessages](../../include/client/ClientMessages.hpp) | The messages the client sends (CONNECT_REQUEST, JOIN_ROOM, PLAYER_INPUT...) |
| [Assets](../../include/client/Assets.hpp) | Loads `config/engine.json`, the skins and the textures of the arena |
| [World](../../include/client/World.hpp) | Copy of the server entities in an engine registry, drawn with the engine draw list |
| [SpriteRenderer](../../include/client/SpriteRenderer.hpp) | The animations of one skin |
| [CharacterSelect](../../include/client/CharacterSelect.hpp) | The character selection screen and the list of skins |
| [Background](../../include/client/Background.hpp) | The animated scenery behind every screen |
| [Views](../../include/client/Views.hpp) | The camera, the game view and the HUD view |
| [Hud](../../include/client/Hud.hpp) | Player cards, timer, countdown, messages |
| [Screens](../../include/client/Screens.hpp) | What the HUD shows in each match phase |
| [Controls](../../include/client/Controls.hpp) | Key bindings and the settings menu |
| [Input](../../include/client/Input.hpp) | Reads the keyboard and the PS5 controller |
| [Audio](../../include/client/Audio.hpp) / [SnapshotSounds](../../include/client/SnapshotSounds.hpp) | Music and sound effects |
| [Colors](../../include/client/Colors.hpp) | Player colors, colorblind palette, shield tint |
| [client.hpp](../../include/client/client.hpp) | Window size, default host and port, controller buttons |

## Game loop

`NetworkClient` has no thread (see [Engine network](../Network/Network.md#client)), so everything happens once per frame, at 60 FPS:

```
events ──► connect ──► read packets ──► send ──► camera ──► draw
```

| Step | What happens |
| --- | --- |
| Events | Keys go to the settings menu, the selection screen, or close the window |
| Connect | Once a character is chosen, CONNECT_REQUEST is sent (and sent again until the server answers) |
| Read packets | Every packet received since the last frame, see [Connection](#connection) |
| Send | PLAYER_READY while the room waits, PLAYER_INPUT every frame |
| Camera | Moves toward the characters, see [Camera](#camera) |
| Draw | Background, then the world through the camera, then the HUD |

## Connection

The client goes through these states (`ConnectionState` in [client.hpp](../../include/client/client.hpp)):

```
CHOOSING ──► CONNECTING ──► CONNECTED
                  │
                  └──────► REJECTED
```

| State | What the player sees | Ends when |
| --- | --- | --- |
| CHOOSING | The character selection | Enter is pressed |
| CONNECTING | "Connecting..." with the host and the port | CONNECT_ACCEPT or CONNECT_REJECT arrives |
| CONNECTED | The arena and the HUD | The window is closed |
| REJECTED | "Connection refused" | The window is closed |

There is no room screen. On ROOM_LIST, the client joins the first room in WAITING with fewer than 4 players, or creates one if there is none (`chooseRoom` in [client.cpp](../../src/client/client.cpp)).

### What is sent and when

| Message | When |
| --- | --- |
| CONNECT_REQUEST | Every 0.5 s while CONNECTING |
| CREATE_ROOM / JOIN_ROOM | Once, on ROOM_LIST |
| PLAYER_READY + skin | Every 0.5 s while the room is in WAITING, also after a match |
| PLAYER_INPUT | Every frame while CONNECTED. All buttons at 0 while the menu is open or the window has no focus |
| DISCONNECT | When the window closes |

The player is ready as soon as he is in the room: the match starts when 2 players or more are there.

### Sequence numbers

The client uses the [sequence numbers](../Protocol/Protocol.md#sequence-numbers) of the engine in two ways:

- A SNAPSHOT that is not newer than the one on screen is ignored, so a late datagram never puts the game back in the past.
- A gap in the numbers is counted as lost packets. The total is printed when the client quits (`Packets lost: 3`).

A broken or too short packet is ignored without crashing.

## World

`World` keeps a copy of the server entities in an engine `registry`, with only the components the draw list reads: `position`, `previous_position` and `sprite`. At every SNAPSHOT:

- An entity whose `id` is new is created in the registry.
- An entity already known is moved. If its `type` changed, the server reused the id: it is a new entity.
- An entity that is no longer in the SNAPSHOT is killed. If it was a BOMB, an explosion is drawn where it was.

Then every frame, `World::draw` fills the `sprite` of each entity and draws the list returned by `build_draw_list`. See [Renderer](../Engine/Renderer.md).

### Layers

| Layer | Entity |
| --- | --- |
| 1 | PLATFORM |
| 2 | ROCK |
| 3 | ITEM |
| 4 | PROJECTILE, BOMB |
| 5 | PLAYER |

The explosions and the names above the characters are drawn after the list, so they are always on top.

### Interpolation

The server sends 60 SNAPSHOTs per second, and the screen may refresh faster. The draw list places each entity between its last two positions, with `alpha` from 0 to 1 since the last SNAPSHOT.

An entity that moved more than `TELEPORT_DISTANCE` (150 px) in one SNAPSHOT respawned or teleported: it is drawn at its new place at once, without sliding across the screen.

### Textures

| Entity | Texture | Without it |
| --- | --- | --- |
| PLAYER | The animation of its skin, see [Skins](#skins) | Rectangle in the player color, blue with a shield |
| ROCK | `rock` in the asset table | Brown rectangle |
| ITEM | `texture` of its definition in `config/items.json` | Light grey rectangle |
| BOMB | `texture` of the bomb item | Dark rectangle |
| PLATFORM | None | Grey rectangle |
| PROJECTILE | None | Yellow rectangle |

A texture is stretched on the hitbox sent by the server. The texture ids are the ones of the asset table. Animations use ids from 1000 (`SKIN_TEXTURE_BASE`), 16 per skin, so they never collide with the table.

## Skins

| Index | Name | Asset |
| --- | --- | --- |
| 0 | Knight | `skin_knight` |
| 1 | Fighter | `skin_fighter` |
| 2 | Warrior | `skin_warrior` |
| 3 | Rogue | `skin_rogue` |

The `path` of the asset in `config/engine.json` is a folder with one png strip per state:

| File | Played when the state is |
| --- | --- |
| `idle.png` | IDLE, and any state without its own file |
| `run.png` | RUN |
| `jump.png` | JUMP, going up |
| `fall.png` | JUMP, going down (optional) |
| `attack.png` | ATTACK (melee) |
| `special.png` | SPECIAL (ranged) |
| `hit.png` | HIT |

- A strip is a row of square images, all as high as the png. Each image stays 0.08 s on screen (`FRAME_DURATION`).
- The visible pixels of the first image of `idle.png` give where the body is. The body is scaled to the height of the hitbox, the feet on its bottom. So a sprite with empty space around the character still fits its hitbox.
- Turned to the left, the image is mirrored.
- With a shield, the sprite is tinted blue.
- The server has no fall state. The client plays `fall.png` when a character in JUMP went down more than 1 px since the last SNAPSHOT.

Our own character always uses the skin chosen on the selection screen, so it is right even before the server got PLAYER_READY. The others use the `skin` of their player in the SNAPSHOT.

## Camera

The camera of the engine (`target_camera`, `update_camera`, settings in the `camera` section of `config/engine.json`) frames every character still in the arena, like in Smash. With nobody in it, it shows the whole arena (1280x720). It moves with the time and not the frames, so it is as smooth on every computer.

| View | Shows | Size |
| --- | --- | --- |
| Background | The whole arena, never zoomed | 1280x720, black bars if the window has another shape |
| Game | What the camera frames | Same shape as the arena |
| HUD | The cards and the messages | The whole window, never stretched |

## Background

Five layers from the asset table, drawn from the back to the front. Each one scrolls to the left at its own speed and repeats forever: the far ones are slower, so the scenery has depth.

| Asset | Speed (px/s) |
| --- | --- |
| `bg_sky` | 0 |
| `bg_stars` | 4 |
| `bg_mountains_far` | 10 |
| `bg_clouds` | 18 |
| `bg_mountains_near` | 28 |

A missing layer is skipped.

## HUD

One card per player at the top of the screen: name, damage in %, one square per life and the icon of the held item (a bomb). In `timer` mode lives are sent as 0, so no squares (see [Match rules](../Server/Rules.md#modes)).

| Phase | Shown |
| --- | --- |
| WAITING | "Waiting for players... (1/2)", then "Get ready!" with 2 players |
| COUNTDOWN | 3, 2, 1 in the middle of the screen |
| FIGHTING | The time left under the cards, in `timer` mode only. Red for the last 10 s |
| MATCH_OVER | "P2 wins!" in the winner color, or "Draw!" |

On PLAYER_LEFT, "P3 left the game" stays 3 s at the bottom of the screen, in the color of that player.

Each character also has its name above it and ours has a small white arrow, so players are never told apart by the color only.

## Controls

| Action | Keyboard | PS5 controller |
| --- | --- | --- |
| LEFT / RIGHT | Left / Right arrows | Left stick or d-pad |
| JUMP | Up arrow | Cross |
| ATTACK | W | Square |
| SPECIAL | X | Circle |
| SHIELD | C | R1 |
| DOWN | Down arrow | Left stick pushed far down |

- The keyboard and the controller work at the same time.
- Keys pressed while the window has no focus are ignored.
- The stick needs 30 % to move and 60 % to go down, so running with the stick a bit down does not drop the player through a platform.

### Key bindings

The `input_bindings` section of `config/engine.json` replaces the default keys:

```json
"input_bindings": { "left": "Q", "right": "D", "jump": "Space", "attack": "J", "special": "K", "shield": "L", "down": "S" }
```

- Actions are `left`, `right`, `jump`, `attack`, `special`, `shield` and `down`. A missing one keeps its default key.
- Keys are a letter, a digit, an arrow (`Left`, `Right`, `Up`, `Down`), `Space`, `Enter`, `Tab`, `Backspace`, `LShift`, `RShift`, `LControl`, `RControl`, `LAlt` or `RAlt`. Case does not matter.
- An unknown key keeps the default one and prints an error.

### Settings menu

P opens the menu on the selection screen ("Settings") and in game ("Paused"). P or Escape closes it.

| Line | How to change it |
| --- | --- |
| The 7 actions | Enter, then the new key. Escape cancels, P cannot be chosen |
| Colorblind mode | Enter switches it |
| Music volume | Left / Right, by 10 |
| Effects volume | Left / Right, by 10 |

Changes are applied at once and are lost when the client quits. In game, the player does not move while the menu is open, but the match goes on.

Escape outside the menu quits the game.

## Colors

| Slot | Color | Colorblind mode |
| --- | --- | --- |
| P1 | Red | Orange |
| P2 | Cyan | Blue |
| P3 | Green | Pink |
| P4 | Yellow | Yellow |

The colorblind colors are the Okabe-Ito palette, easy to tell apart with every kind of color blindness. Skins keep their real colors: the slot color is used for the cards, the names and the rectangles.

## Sound

Files in `assets/sounds/`, all optional:

| File | Played when |
| --- | --- |
| `music.ogg` | From the start, in a loop |
| `jump.ogg` | A character starts a jump |
| `attack.ogg` | A character starts an ATTACK or a SPECIAL |
| `hit.ogg` | A character is hit |
| `ko.ogg` | A player loses a life |

The server sends no sound event, so `playSnapshotSounds` compares each SNAPSHOT with the previous one. Several sounds can play at the same time.

## Adding things

### A texture for an entity type

1. Add the png to `assets/sprites/` and its entry to the asset table of `config/engine.json`.
2. Load it in `loadArena` ([Assets.cpp](../../src/client/Assets.cpp)) and give it to the world with a setter, like `setRockTexture`.
3. In `World::fillSprite`, call `fillTexture` with its id and its layer for that type.

### A skin

1. Add a folder with its png strips (see [Skins](#skins)) and its asset to `config/engine.json`.
2. Add it to `SKINS` in [CharacterSelect.hpp](../../include/client/CharacterSelect.hpp) and increase `SKIN_COUNT`.
3. The server only accepts skins below its own `SKIN_COUNT` ([Protocol.hpp](../../include/protocol/Protocol.hpp)): increase it too.

### A sound effect

1. Add a value to `SoundEffect` and its file name in `Audio::load` ([Audio.cpp](../../src/client/Audio.cpp)).
2. Play it in `playSnapshotSounds` when the change it stands for appears between two SNAPSHOTs.
