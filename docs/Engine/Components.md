# Component catalog

Shared by the engine, the server and the client. No SFML types. Namespace `component`.

| Header | Content |
| --- | --- |
| `engine/components/components.hpp` | Generic components: usable by any game built on the engine |
| `engine/render/render_components.hpp` | `sprite`, `previous_position` (see `Renderer.md`) |
| `components/components.hpp` | Smash rules. It includes the two above: server and client can include only this one |

## Conventions

| Quantity | Unit | Note |
| --- | --- | --- |
| Position | pixels | Top-left corner of the entity's rectangle |
| Y axis | down | `+y` goes down, so a jump has a **negative** `y` velocity |
| Velocity | px/s | |
| Acceleration | px/s² | |
| Time | seconds | `r.dt()` is in seconds |

- Include paths are relative to `include/`: `#include "engine/ecs/registry.hpp"`. Compile with `-Iinclude -std=c++20`.
- A system reads time only through `r.dt()`. It never creates a timer: `fixed_timestep` lives in the main loop.
- The engine never depends on SFML. Keys are read on the client only.
- The server is authoritative: it decides damage, KO and collisions.

## Engine components

### Movement and physics

| Component | Fields | Description |
| --- | --- | --- |
| `position` | `vec2 p` | Position in px |
| `velocity` | `vec2 v` | Velocity in px/s |
| `gravity_scale` | `float scale` (default 1) | Gravity multiplier: `1` player, `0` straight projectile |
| `grounded` | `bool on_ground` | True when standing on a solid. Recomputed every tick: do not write it |

### Collisions

| Component | Fields | Description |
| --- | --- | --- |
| `collider` | `vec2 size`, `vec2 offset` | Physical body, relative to `position` |
| `solid` | (marker) | Blocks from every side |
| `one_way` | (marker) | Platform that blocks only an entity that falls onto it (see `Physics.md`). Do not add `solid` |
| `drop_through` | `float time_left` | Seconds during which the entity ignores `one_way` platforms |

### Attacks and lifetime

| Component | Fields | Description |
| --- | --- | --- |
| `hit_box` | `vec2 size`, `vec2 offset`, `float base_damage`, `float base_knockback`, `float knockback_scale` | Attack zone. Damage in %, knockback in px/s, `knockback_scale` in px/s per % of the target's damage |
| `owner` | `std::size_t id` | Entity that owns this one (e.g. who fired the projectile) |
| `touches` | `std::vector<std::size_t> victims` | Rewritten every tick by `hit_report_system` (see `Physics.md`) |
| `lifetime` | `float live_time` | Seconds before the entity is destroyed |
| `charge` | `bool held`, `float time`, `float max_time` (default 1) | Charge of an action. `time` grows while `held` (`charge_system`); the game resets it. See `Physics.md` |
| `state` | `player_state current` | Current action |
| `lives` | `int count` (default 3) | Remaining lives |
| `damage` | `float percentage` | Accumulated damage in % |

The damage and knockback fields of `hit_box` are game data that stayed in the engine so as not to break the server. They are meant to move to the game layer; the engine only needs `size` and `offset`.

### Render

`sprite` (`texture_id`, `source`, `display_size`, `color`, `layer`, `visible`) and `previous_position` (`p`, `initialized`): see `Renderer.md`.

## Game components (`components/components.hpp`)

| Component | Fields | Description |
| --- | --- | --- |
| `state` | `player_state state` | Current action: `IDLE`, `ATTACK`, `SPECIAL_ATTACK`, `HIT`, `SHIELD` |
| `lives` | `int lives` (default 3) | Remaining lives |
| `damage` | `float percentage` | Accumulated damage in % |
| `arena_bounds` | `vec2 min`, `vec2 max` | Play area in px. One entity only. A character whose collider centre leaves it loses a life (`ko_system`) |
| `spawn_point` | `vec2 p` | Where the character respawns after a KO |
| `eliminated` | (marker) | No life left: the character no longer answers inputs |
| `input_actions` | `left`, `right`, `down`, `jump`, `attack`, `special`, `shield` (bool) | Player intentions for this tick |
| `move_stats` | `run_speed` (400), `jump_speed` (900), `accel` (60000), `drag` (1200), `max_jumps` (2) | Movement parameters in px/s and px/s². `max_jumps` = 1 disables the double jump |
| `jump_state` | `jumps_left`, `was_held`, `rising`, `coyote_left`, `buffer_left` | Jump bookkeeping, written only by `input_system` (see `Physics.md`) |
| `item` | `effect`, `value`, `duration`, `kind` | A pickable item on the ground. `effect`: `HEAL`, `SPEED`, `JUMP`, `BOMB` |
| `held_item` | `kind` | Item held by a player (a bomb), thrown by the attack button |
| `boost` | `speed_mult`, `speed_left`, `jump_mult`, `jump_left` | Active speed and jump boosts (multiplier valid while `*_left` > 0) |
| `bomb` | `owner`, `fuse_left`, `arm_left`, `radius`, `damage`, `knockback`, `knockback_scale`, `bounce`, `prev_velocity` | A thrown bomb. See `docs/Game/items.md` |

### Input

`input_system` reads `left`, `right` and `jump`:

- The horizontal velocity moves toward the wanted speed by `accel` (very high: almost instant). When the character is launched (|vx| > `run_speed`) or glides in the air without pressing a key, it slows down by `drag` instead.
- `HIT`: no control, only `drag` applies, so a knockback is not overwritten.
- `SHIELD`: the character stops (horizontal velocity 0, no jump).
- A jump is possible only while `grounded`. Active boosts multiply `run_speed` and `jump_speed`.

`drop_input_system` turns `down` into `drop_through` (0.2 s) when the character stands on the ground, except in `HIT` and `SHIELD`. `attack`, `special` and `shield` are handled by the server (combat), not by the engine.

Who fills `input_actions`: the **server**, from the packets received from the players. The client reads the keyboard (SFML, through its key bindings) and sends buttons.

## Adding a component

1. Add it to `components/components.hpp` with its units in a comment. A field never has the name of its struct: MSVC, the Windows compiler, rejects `struct lives { int lives = 3; }`.
2. Register it in `register_components`.
3. Add it to this page.
