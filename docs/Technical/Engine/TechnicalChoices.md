# Technical choices

Why the engine is built the way it is, what was rejected, and what each choice costs.
For *how* to use it, see the other pages of this folder. Rules of thumb: **simple and readable first, fast enough for 4 players at 60 Hz, nothing that the game does not need.**

## 1. Layers and dependencies

| Choice | Why | Cost |
| --- | --- | --- |
| The game depends on the engine, never the reverse (`engine_core` has no dependency) | The engine can be reused for another game and tested alone (`test_engine_standalone.cpp` must compile without `components/` and `game/`) | Some game data still lives in the engine (`hit_box` damage fields): known debt |
| Separate CMake targets: `engine_core`, `engine_network` (Asio), `engine_render` (SFML) | The server builds without SFML (`-DBUILD_CLIENT=OFF`); Asio and SFML stay in one place | More targets to maintain |
| `nlohmann_json` only in `.cpp` files | No JSON type leaks into headers: faster builds, free to change the library | Config parsing code is not header-only |
| C++20, Conan for dependencies | Designated initialisers (`aabb_config{.pos=...}`), aggregate `emplace`, reproducible installs | Needs a recent compiler |

## 2. ECS

**Sparse arrays, not archetypes.** Each component type has a `sparse_array<T>`: a `std::vector<std::optional<T>>` indexed by entity ID.

- Why: trivial to read, debug and write in a school project; adding or removing a component is O(1); an entity ID is a direct index (no lookup).
- Alternatives: archetypes / dense packed arrays (better cache use, much more code and harder iteration while editing).
- Cost: one slot per entity ID per component (memory grows with the highest ID, and `sizeof(optional<T>)` is paid by empty slots). Fine here: a match has a few hundred entities at most.

**`zipper` / `indexed_zipper` iterate by intersection.** Range-for over the entities that own *all* given arrays. Const arrays give const references, so a system's signature shows what it reads and what it writes.

**Systems are plain functions, run in registration order.** `registry::add_system<Cs...>(f)` stores a `std::function` that fetches the arrays and calls `f`.

- Why: the order of the tick is explicit and visible in one place (`register_physics_systems`). No scheduler, no dependency graph, no hidden reordering.
- Cost: the author must register in the right order (input, physics, gameplay). No parallel systems.

**Deferred commands (`*_later`).** Adding/removing components or killing entities inside a loop would invalidate iterators, so the `_later` functions queue a command applied **after each system**.

**Resources.** One object per type owned by the registry (physics config, explosion log). Used for global data that is not tied to an entity. Lookup is a hash, so a system fetches it once at its top.

**Entity IDs are reused, without a generation counter.** Simpler and enough because the game never keeps a handle after `kill_entity`. Cost: a stale handle is not detected (documented limitation).

**Templates in headers, the rest in `.cpp`.** `sparse_array` and `zipper_iterator` define their code in a `.tpp` included by the `.hpp` (a template definition must be visible where it is used; putting it in a `.cpp` caused link errors). Non-template code (`registry`, `fixed_timestep`, systems) is compiled from `src/`.

**Single-threaded registry.** One thread owns it; other threads talk to it through thread-safe queues. No locks in the hot path.

## 3. Time: fixed timestep

- **Fixed tick (60 Hz) with an accumulator** (`fixed_timestep`). Simulation is deterministic and independent of the frame rate; physics never gets a huge `dt`.
- **Safety caps**: a frame longer than 0.25 s is clamped and at most 5 catch-up ticks run per frame, so a lag spike cannot trigger a spiral of death (the game slows down instead).
- **Render interpolation**: `snapshot_system` copies `position` into `previous_position` once per tick, before anything moves. The renderer draws between the two with `alpha`. Cost: a frame displayed is up to one tick late (about 16 ms) and teleports must reset `previous_position.initialized`.
- **Same loop on client and server** (`fixed_timestep` is shared).
- **Hitstop** is `registry::freeze(seconds)`: systems keep running with `dt() == 0`. Why: simplest possible, no per-entity flag in every system, input edges and hit reports keep working, and the client sees the freeze for free (unchanged snapshots). Cost: it freezes the whole world, and game timers must read `registry::dt()` rather than the raw tick duration.

## 4. Physics

A platform fighter needs *control and feel*, not realism, so physics is a small custom module instead of a library (Box2D and similar would fight the design: rotation, restitution and friction we do not want).

| Choice | Why | Cost |
| --- | --- | --- |
| Axis-aligned rectangles (`aabb`) only | Cheap, exact, matches sprites and platforms | No slopes, no rotation |
| Move X then resolve, move Y then resolve | Robust landing / wall behaviour, easy to know which axis blocked (sets `grounded`) | Corner cases at exact corners |
| `solid` and `one_way` are separate markers and systems | A one-way platform needs a different rule (only when falling from above, swept test with 1 px tolerance) | Two systems to keep in order |
| No continuous collision for solids | Cheaper; instead a rule: **a solid must be thicker than `max_fall_speed * dt`** | Thin floors are forbidden |
| `max_fall_speed` cap and `gravity_scale` multiplier | Predictable falls; projectiles use scale 0 | |
| Horizontal speed moves **toward** a target (`approach`), with `accel` for control and `drag` for knockback | A knockback decays smoothly and is never cancelled by input; one parameter (`drag`) tunes the slide | No real ground friction |
| `grounded` is written only by collision systems | One source of truth | Systems that read it see last tick's value |
| Jump logic in `input_system` with a `jump_state` component | Coyote time, jump buffer, double jump, short hop and fast fall are all frame-based timers: they need per-character state and the `dt` | Components `move_stats` + `jump_state` are required on a character |

## 5. Combat contract

`hit_report_system` only **reports overlaps**: `touches.victims` lists every entity with a `collider` that the `hit_box` overlaps (owner excluded). It has no memory and also lists solids.

- Why: what a hit *means* (damage, shield, team, once per attack) is game logic. The engine stays generic and the rules stay in the game.
- Cost: the game must filter targets and remember who was already hit.
- `charge` / `charged_hit_box` follow the same idea: the engine provides the timer and the pure scaling function, the game decides when to charge and fire.

## 6. Input

The engine and the game systems read `input_actions` (booleans), never a keyboard. The client reads SFML keys and sends a button bitmask; the server fills `input_actions`.

- Why: the same simulation works for a local test, a network player or a bot; the engine has no SFML.
- **Edge detection is done in the simulation** (`jump_state.was_held`) because the network sends the *held* state, not events. Key bindings are plain strings in the config; the client converts them.

## 7. Rendering contract

The engine **describes** what to draw (`build_draw_list`: `position`, `previous_position`, `sprite` -> `draw_item`), the renderer **executes** it. The renderer never asks what an entity is.

- Why: no SFML in the engine, the renderer is replaceable, the draw code is one loop.
- **Camera and shake are pure maths** (`target_camera`, `update_camera`, `shake_offset`). The client only converts the result to an `sf::View`. Smoothing uses `1 - exp(-speed * dt)`, so it is frame-rate independent and never overshoots. Shake is deterministic (sum of sines, no `rand()`), amplitude `trauma²`, scaled by zoom. The offset is applied to the view only, so the camera never drifts.

## 8. Configuration and assets

- **One JSON file, strict parsing**: a missing field keeps its default, but an unknown key or a bad value is an error with the key name. A typo must never be silently ignored.
- **Fail at startup**, not during a match (all errors are `std::runtime_error`).
- **Asset table shared by server and client**: the same `assets` section gives the same ids. The server sends ids only and never loads files; the client falls back to a placeholder (id 0) on an unknown id, so it never crashes. Ids are never reused or renumbered because they travel in packets.

## 9. Network (`engine_network`)

| Choice | Why | Cost |
| --- | --- | --- |
| **UDP** with Asio, fully hidden behind `NetworkServer` / `NetworkClient` / `Packet` | Snapshots and inputs are replaced every tick: an old one is worthless, so TCP retransmission and head-of-line blocking would only add latency. The game never touches a socket | No reliability or ordering from the transport |
| 2-byte **sequence number** added by the engine on every datagram, with wrap-around comparison (`isNewerSequence`) | The engine provides the tool; the **game decides** whether to drop a late packet (useless for an input, mandatory to read for "player left") | The engine does not filter by itself |
| Number written on the **network thread** when the datagram leaves | The numbers follow the real send order from several threads, with no mutex around the counter | |
| One **network thread** + game thread(s), joined by mutex-protected `PacketsQueue` | No data race on the registry; `receiveAll()` swaps the whole queue so the lock is held for an instant | One copy of the data per hop |
| Plain `std::thread`, no thread library | No dependency, works on Intel and AMD, nothing more is needed | |
| `RoomManager<Rules>` template | The lobby / room logic is engine code, the game gives its own rules (opcodes, limits, timeout) | Template code in headers |
| Server-authoritative simulation | One truth, no cheating on damage or KO; clients only send buttons | Latency is visible to the player |

## 10. Metrics

`metrics` keeps named timing series over a sliding window (120 samples) and an RAII `scoped_timer`. Not thread-safe on purpose: **one instance per thread** (per room on the server), so there is no lock in the loop being measured.

## 11. Known trade-offs and debt

| Item | Status |
| --- | --- |
| `hit_box` carries damage / knockback fields | Debt: move to a game component |
| No generation counter on entity handles | Accepted: handles are never kept after a kill |
| No ground friction, no slopes, no rotation | Accepted: not needed by the game |
| `shake_config` is not in the JSON config | Code defaults for now |
| Hitstop freezes the whole world, not only attacker and victim | Accepted: simple and readable; per-entity freeze would touch every system |
| `engine_render` target has no source yet | The renderer is still in the client |
