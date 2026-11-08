# Component catalog

Shared by the engine, the server and the client. Same definitions everywhere, no SFML types. Header: `components/components.hpp`, namespace `component`.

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

## Movement and physics

| Component | Fields | Description |
| --- | --- | --- |
| `position` | `vec2 p` | Position in px |
| `velocity` | `vec2 v` | Velocity in px/s |
| `gravity_scale` | `float scale` (default 1) | Gravity multiplier: `1` player, `0` straight projectile |
| `grounded` | `bool on_ground` | True when standing on a solid. Recomputed every tick: do not write it |

## Collisions

| Component | Fields | Description |
| --- | --- | --- |
| `collider` | `vec2 size`, `vec2 offset` | Physical body, relative to `position` |
| `solid` | (marker) | Blocks from every side |
| `one_way` | (marker) | Blocks from the top only (no system yet) |
| `arena_bounds` | `vec2 min`, `vec2 max` | Play area in px. Leaving it means KO (no system yet) |

## Combat

| Component | Fields | Description |
| --- | --- | --- |
| `hit_box` | `vec2 size`, `vec2 offset`, `float base_damage`, `float base_knockback`, `float knockback_scale` | Attack zone. Damage in %, knockback in px/s, `knockback_scale` in px/s per % of the target's damage |
| `owner` | `std::size_t id` | Entity that owns this one (e.g. who fired the projectile) |
| `touches` | `std::vector<std::size_t> victims` | Rewritten every tick by `hit_report_system` (see `physics.md`) |
| `lifetime` | `float live_time` | Seconds before the entity is destroyed |
| `state` | `player_state current` | Current action |
| `lives` | `int count` (default 3) | Remaining lives |
| `damage` | `float percentage` | Accumulated damage in % |

`player_state`: `IDLE`, `ATTACK`, `SPECIAL_ATTACK`, `HIT`, `SHIELD`.

## Control

| Component | Fields | Description |
| --- | --- | --- |
| `input_actions` | `left`, `right`, `down`, `jump`, `attack`, `special`, `shield` (bool) | Player intentions for this tick |
| `move_stats` | `float run_speed` (400), `float jump_speed` (900) | Movement parameters in px/s |

`input_system` currently reads `left`, `right` and `jump` only, and does nothing while `state` is `HIT` (so a knockback velocity is not overwritten). While `state` is `SHIELD`, it stops the character (horizontal velocity 0, no jump), and `drop_input_system` ignores `down`.

Who fills `input_actions`:

- **Client**: from the keyboard, through its key bindings (SFML, client only).

- **Server**: from the packets received from the players.

## Adding a component

1. Add it to `components/components.hpp` with its units in a comment. A field never has the name of its struct: MSVC, the Windows compiler, rejects `struct lives { int lives = 3; }`.
2. Register it in `register_components`.
3. Add it to this page.
