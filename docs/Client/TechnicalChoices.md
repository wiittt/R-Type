# Technical choices: client

Why the client is built the way it is, what was rejected, and what each choice costs. For *how* it works, see [Client](../../Client/Client.md). For the engine side, see [Engine technical choices](../Engine/TechnicalChoices.md).

Rules of thumb: **the server decides, the client shows. Never crash on bad data or a missing file. Simple and readable first.**

## 1. Language and libraries

| Choice | Why | Cost |
| --- | --- | --- |
| C++20 | Same language and build as the engine and the server: the client links `engine_core` and `engine_network` directly and shares `protocol/Protocol.hpp` | Long build times compared to a scripting language |
| SFML 3 for the window, graphics, input and audio | One C++ library for everything the client needs, cross-platform (Linux and Windows), available on Conan | Less control than OpenGL, 2D only |
| Conan for dependencies | Same versions on every computer, no manual install, same tool as the rest of the project | One more tool to learn |

### Graphics library comparison

| | SFML 3 | SDL2 | raylib | Qt |
| --- | --- | --- | --- | --- |
| API | C++, classes | C | C | C++, big framework |
| Window, 2D drawing, input, audio, gamepad | All included | Window and input, drawing and audio need extra modules (SDL_image, SDL_mixer) | All included | Included, but built for apps rather than games |
| Code for "draw a textured sprite" | A few lines | Texture, renderer and rect management by hand | A few lines | Scene graph or QPainter |
| Conan package | Yes | Yes | Yes | Yes, very heavy |
| Fits our team | Already used in previous Epitech projects | New API to learn | Close to SFML, but C style | Far too large for a 2D game |

SFML was kept because it covers every need of the client with idiomatic C++ and the smallest amount of code. SDL2 would give more control and better console support, which the project does not need.

## 2. Architecture

| Choice | Why | Cost |
| --- | --- | --- |
| One thread | The engine's `NetworkClient` has no thread: `receiveAll()` is called once per frame. No mutex, no data race, easy to debug | A frame that takes too long delays the reading of packets. Fine at 60 FPS |
| Small modules (`Assets`, `World`, `Hud`, `Controls`, `Views`...) with free functions and small classes, no inheritance | Each file has one job and can be read alone. `client.cpp` only keeps the main loop | More files |
| No game logic in the client | The server is authoritative (see [Protocol](../../Protocol/Protocol.md#1-overview)). The client cannot disagree with the server, and cheating on damage or KOs is impossible | Every action waits for the server: latency is visible |

## 3. Showing the server state

### World as an ECS mirror

The client keeps a copy of the server entities in an engine `registry`, with only `position`, `previous_position` and `sprite`. The engine's `build_draw_list` then says what to draw, where and in which order.

| | Draw list from the engine (kept) | One draw function per type (before) |
| --- | --- | --- |
| Draw order | `sprite.layer`, sorted by the engine | Order of the code |
| Smoothing | Done once by the engine for every entity | Written again for each type |
| New entity type | Fill its `sprite`, nothing to draw by hand | A new draw function |
| SFML in the engine | None | None |

Cost: a snapshot entity and its registry entity must be kept in sync (`World::applySnapshot`), and the server can reuse an id for another type, which the client must detect.

### Interpolation, not prediction

| Technique | What it does | Why not / why |
| --- | --- | --- |
| **Interpolation (kept)** | Draws each entity between its last two received positions | Simple, never shows a wrong position, works with any server rule |
| Extrapolation | Guesses the next position from the speed | Characters overshoot and snap back when they stop or get hit |
| Client-side prediction with rollback | Runs the game locally and corrects with the server | Needs the full simulation on the client and a rollback system: far more code and bugs for a 4-player LAN game |

Cost: what is drawn is up to one tick (about 16 ms) behind the newest snapshot, plus the network latency. An entity that moved more than 150 px in one snapshot is a respawn or a teleport: it is drawn at its new place without sliding.

### Late and lost snapshots

UDP can reorder datagrams. The client only accepts a SNAPSHOT newer than the one on screen (`isNewerSequence`, engine), so the game never goes back in time. Each SNAPSHOT holds the whole state, so a lost one is simply replaced by the next. Gaps in the sequence numbers are counted as lost packets.

### Events found by comparing snapshots

The server sends no "hit", "jump" or "KO" event (PLAYER_DIED is defined but not sent). Sounds, the screen shake, the fall animation and the bomb explosions are found by comparing two snapshots: a state that changed, lives that went down, a bomb that disappeared, a character going down while in JUMP.

| | Compare snapshots (kept) | Event messages |
| --- | --- | --- |
| Lost datagram | The next snapshot still shows the change | The event is lost |
| Server work | None | A new message per event |
| Precision | One tick (16 ms) | Exact |

## 4. Sprites and assets

| Choice | Why | Cost |
| --- | --- | --- |
| One png strip of square images per state (`idle.png`, `run.png`...) | Easy to make and to check in any image viewer, no metadata file | Every image of a skin has the same size |
| Body size measured from the visible pixels of `idle.png` | The sprite fits the server hitbox even with empty space around the character, with no hand-written offsets | A strange first idle image gives a wrong size |
| Asset table shared with the server (`config/engine.json`) | Same ids on both sides, the server sends ids and never files | Ids must never be renumbered |
| A missing texture is a colored rectangle, never a crash | The game is always playable, even with a broken asset folder | A missing file can go unnoticed, so it is printed in the terminal |
| Background layers scroll with the time, not the frames | Same speed on every computer | |

Alternatives for animations: a texture atlas with a JSON description (Aseprite, TexturePacker) gives free image sizes, but adds a file format to parse and a tool to install for every artist.

## 5. Input

| Choice | Why | Cost |
| --- | --- | --- |
| The client sends the buttons **held** every frame, not key events | Matches the protocol: a lost PLAYER_INPUT is replaced by the next one, and it also works as a heartbeat | 60 small datagrams per second |
| Keyboard and controller read by polling (`isKeyPressed`, `getAxisPosition`) | Gives the held state directly, nothing to remember between events | |
| Keyboard and PS5 controller at the same time | No setting to choose a device | |
| Keys read from `config/engine.json` as names ("Q", "Space") | Readable by anyone, no SFML key codes in the config | A list of key names to keep in the client |
| Stick deadzones (30 % to move, 60 % to go down) | Running with the stick a bit down must not drop through a platform | Fixed values, not in the menu |
| No input while the window has no focus or the menu is open | Typing in another window must not move the character | |

## 6. Camera and views

The camera framing and smoothing come from the engine (pure maths, see [Camera](../../Engine/Camera.md)). The client only turns the result into an `sf::View`.

| View | Why |
| --- | --- |
| Game view through the camera, black bars if the window has another shape | The arena never looks stretched |
| HUD view of the whole window, scaled without stretching | Cards and texts stay readable at every window size and never zoom with the camera |
| Background view of the whole arena, never zoomed or shaken | The scenery stays calm while the action moves |

The screen shake is also computed by the engine and only moves the view, so the camera never drifts.

## 7. Accessibility

| Choice | Why |
| --- | --- |
| Colorblind mode with the Okabe-Ito palette | A palette designed to be told apart with every common kind of color blindness |
| In colorblind mode the skins are tinted with the player color (60 % color, 40 % white) | Players are told apart in the arena, not only in the HUD, and the skin details stay visible |
| Name above each character and an arrow above ours | Players are never told apart by the color only |
| Every key can be changed in the menu | Players with another keyboard layout or a disability can choose their keys |
| Separate music and effects volumes | Some players need the sounds but not the music, or the opposite |

## 8. Storage

The client stores **nothing** of its own.

| Data | Where | Persistence |
| --- | --- | --- |
| Game config, key bindings, asset table | `config/engine.json`, `config/items.json` in the repository | Read only, versioned with git |
| Sprites, sounds, font | `assets/` in the repository | Read only |
| Settings changed in the menu (keys, volumes, colorblind) | Memory | Lost when the client quits |
| Game state | Memory, rebuilt from every SNAPSHOT | None: the server holds the truth |

| Option | For | Against |
| --- | --- | --- |
| **Memory only (kept)** | Nothing to corrupt, nothing to migrate, no write rights needed | Settings must be set again at each launch |
| JSON settings file in the user folder | Settings kept, same library as the config | Must handle a broken or old file, and the user folder differs on Linux and Windows |
| Database (SQLite) | Queries, history | Far too much for a few settings |

Reliability: every file the client reads has a fallback (default config, rectangles, no sound), so a broken or missing file never stops the game. Only the font is required, because without it no text can be shown.

Saving the settings in a JSON file is the natural next step.

## 9. Security

UDP has no connection and the protocol has no authentication (see [Protocol](../../Protocol/Protocol.md#9-errors-and-robustness)). The client never trusts what it receives:

| Threat | Protection |
| --- | --- |
| Datagrams from another address | Ignored by the engine's `NetworkClient`: only the server address is read |
| Too short, too big or broken packet | Size checked by the engine (3 to 1400 bytes). Every packet is decoded inside a `try`, a broken one is ignored without crashing |
| Old or replayed SNAPSHOT | Ignored if its sequence number is not newer than the one on screen |
| Out-of-range values (skin, held item, slot) | Checked before use: an unknown skin uses the first one, an unknown item has no icon, an unknown slot is white. No array is read out of bounds |
| A modified client cheating | Impossible on damage, KOs or position: the client only sends buttons, the server runs the game |
| Malicious image or sound files | The client only loads files from its own `assets/` folder. The server sends ids, never files, so no file from the network is ever parsed |

### Dependencies

The main attack surface of the client is in its libraries: SFML and the decoders it uses for images, fonts and sounds (libpng, freetype, zlib, vorbis, flac). They only read local files, which lowers the risk, but they must stay up to date.

| Long-term monitoring | How |
| --- | --- |
| Known vulnerabilities in dependencies | Versions are pinned in `conanfile.txt`. Check the security advisories of SFML and its dependencies (GitHub, Conan Center) before each release, and update the pinned versions |
| Network health | Lost packets are counted and printed when the client quits. The engine's `NetworkStats` can be shown in game |
| Crashes on bad data | Any crash found with a broken packet becomes a test in the protocol tests |

## 10. Known trade-offs

| Item | Status |
| --- | --- |
| Settings are lost when the client quits | Accepted for now, a JSON settings file is the next step |
| No client-side prediction | Accepted: a LAN game with 4 players, interpolation is enough |
| The client joins the first free room, there is no room screen | Accepted: one click to play. The protocol already allows a room screen (LIST_ROOMS) |
| Events found by comparing snapshots, not sent by the server | Accepted: robust to packet loss, one tick of precision |
| Platforms and projectiles have no texture | Colored rectangles for now |
| In colorblind mode the shield tint is close to the blue of P2 | Known, the shield could get another color in this mode |
