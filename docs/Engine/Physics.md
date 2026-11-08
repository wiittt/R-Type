# Physics and gameplay systems

Engine-level physics and collision reporting, built on the ECS (see `ECS.md`).
No dependency on SFML or networking: the same code runs on the server and the client.

## Conventions

- Units: position in **pixels**, velocity in **px/s**, acceleration in **px/s²**, time in **seconds**.
- The Y axis points **down**. A position is the **top-left corner** of the body.
- A `collider` / `hit_box` rectangle is `position + offset`, of size `size`.
- Two rectangles that only share an edge do **not** overlap.

## Setup (server and client)

```cpp
#include "game/game_systems.hpp"

registry r;
r.set_resource<physics_config>(cfg.physics);  // optional, before register_physics_systems (see Config.md)
register_components(r);       // all components of the catalog (see Components.md)
register_physics_systems(r);  // engine and game systems, in the right order
// other game systems (combat, rounds...) are added AFTER this call
```

Then run `r.run_systems(dt)` at a fixed rate (`fixed_timestep`).

A game that does not use the Smash rules can call `register_engine_components` and `register_engine_systems` (engine layer only).
`register_engine_systems` stores a default `physics_config` resource if none exists.

## Systems (execution order)

Systems 6 to 13 belong to the engine (`register_engine_systems`); the others to the game layer (`game/game_systems.hpp`).

| # | System | Reads | Writes |
| --- | --- | --- | --- |
| 1 | `snapshot_system` | `position` | `previous_position` (render interpolation) |
| 2 | `boost_system` | `boost` | counts the boosts down |
| 3 | `bomb_prepare_system` | `velocity` | `bomb.prev_velocity` (before gravity and collisions) |
| 4 | `input_system` | `input_actions`, `move_stats`, `state`, `grounded`, `boost`, `jump_state` | `velocity` (x, jumps, short hop, fast fall), `jump_state` |
| 5 | `drop_input_system` | `input_actions`, `state`, `grounded` | `drop_through` |
| 6 | `drop_through_system` | | counts `drop_through.time_left` down |
| 7 | `gravity_system` | `gravity_scale`, resource `physics_config` | `velocity.y` (capped by `max_fall_speed`) |
| 8 | `move_and_collide_system` | `collider`, `solid` | `position`, `velocity`, `grounded` |
| 9 | `one_way_platform_system` | `collider`, `one_way`, `drop_through` | `position`, `velocity.y`, `grounded` |
| 10 | `position_system` | `velocity` | `position` (only entities **without** `collider`) |
| 11 | `hit_report_system` | `position`, `hit_box`, `collider`, `owner` | `touches` |
| 12 | `lifetime_system` | `lifetime` | destroys the entity at zero (deferred) |
| 13 | `charge_system` | `charge` | `charge.time` (grows while `held`) |
| 14 | `ko_system` | `collider`, `lives`, `spawn_point`, `arena_bounds` | `lives`, respawn, `eliminated` |
| 15 | `pickup_system` | `item`, `collider`, `lives` | `damage`, `boost`, `held_item`, destroys the item |
| 16 | `bomb_system` | `bomb`, `collider`, `lives` | bounce, explosion log, destroys the bomb |

## Which components make an entity

| Kind | Components |
| --- | --- |
| **Solid** (floor, wall) | `position`, `collider`, `solid` (and **no** `velocity`) |
| **One-way platform** | `position`, `collider`, `one_way` (and **no** `solid`, no `velocity`) |
| **Actor** (player, item, bomb) | `position`, `velocity`, `collider`, `grounded`, `gravity_scale` (+ `input_actions`, `move_stats`, `state`, `drop_through` if player controlled) |
| **Free mover** (projectile, rock) | `position`, `velocity` (+ `gravity_scale`), **no** `collider` |
| **Attack** | `position`, `hit_box`, `touches` (+ `owner`, `lifetime`, `velocity` for a projectile) |

## Platforms

A `one_way` platform blocks only an entity that **falls** (`velocity.y > 0`) and whose feet were above the top of the platform at the start of the tick. The test is swept, so a fast entity cannot tunnel through. Coming from below or from the side, the entity passes through.

Holding "down" on the ground gives the entity a `drop_through` of 0.2 s: it ignores platforms for that time and falls through. "Down" in the air does nothing.

## Knockback and control

`input_system` moves the horizontal velocity toward the wanted speed by `accel` (60000 px/s², almost instant). A launched character (|vx| > `run_speed`), a character gliding in the air with no key pressed, or a character in `HIT` slows down by `drag` (1200 px/s²) instead: a knockback decays smoothly and is never cancelled by the input. In `HIT` there is no control at all.

## Jumps

`input_system` handles the jump with the `jump_state` component (written only by this system). `move_stats.max_jumps` is the number of jumps (2 by default: one from the ground, one in the air). Constants are in `components/components.hpp`.

- **Press, not hold**: one press of `jump` is one jump (`jump_state.was_held` detects the rising edge).
- **Multi-jump**: the ground jump uses the full `jump_speed`; each air jump uses `AIR_JUMP_MULT` (0.85) of it. Jumps are refilled while `grounded`. Leaving the ground without jumping uses up the ground jump.
- **Coyote time** (`COYOTE_TIME`, 0.1 s): the ground jump stays available right after leaving a platform.
- **Jump buffer** (`JUMP_BUFFER_TIME`, 0.1 s): a press made just before landing is kept and played on landing.
- **Variable height**: releasing `jump` while rising from a jump caps `velocity.y` at `SHORT_HOP_RATIO` (0.5) of `jump_speed`. A knockback is never cut (`jump_state.rising` is only set by a jump).
- **Fast fall**: holding `down` in the air while falling raises `velocity.y` to at least `FAST_FALL_SPEED` (1400 px/s).
- `HIT` and `SHIELD` still block the control; the timers keep running.
- A character needs `jump_state` (and `move_stats`) in addition to the actor components, otherwise `input_system` skips it.

## Hitstop (freeze)

`registry::freeze(seconds)` freezes the simulation: while it lasts, `run_systems` still runs every system but `dt()` is 0, so nothing moves, falls or counts down (gravity, positions, `lifetime`, `drop_through`, charge, jump timers). Several calls keep the longest one. `registry::frozen()` tells if a freeze is active.

Usage: call `freeze` when a hit connects (about 0.05 s, longer for a strong hit or a KO). The server sends unchanged positions, so the client shows the freeze with no extra code.

Game timers (attack duration, hitstun, rocks, items) must use `registry::dt()` and not the raw tick `dt`, or they keep running during the freeze.

## Charged attack

`component::charge { held, time, max_time }`. `charge_system` adds `dt` to `time` while `held` (capped at `max_time`). It never resets: the game reads the ratio, then sets `time = 0`.

- `charge_ratio(charge)`: 0 (nothing) to 1 (full).
- `charged_hit_box(base, ratio, scaling)`: returns a copy of `base` with damage, knockback (`base_knockback` and `knockback_scale`) and size multiplied. `charge_scaling` gives the multiplier at full charge (defaults: damage x2, knockback x1.8, size x1.3), interpolated linearly with `ratio`. `ratio = 0` returns `base` unchanged. The edge of the box close to the character stays in place when it grows.

Typical flow (server): `held = attack button`; on release, `ratio = charge_ratio(c)`, `c.time = 0`, spawn the `hit_box` with `charged_hit_box(base, ratio)`.

## KO

`ko_system` runs only if exactly one entity has `arena_bounds`. When the **centre** of a character's `collider` leaves the arena, it loses a life. With lives left it respawns at `spawn_point` (velocity 0, damage 0, state `IDLE`, `previous_position.initialized = false`). Without lives it gets the `eliminated` marker and no longer answers inputs; it keeps falling, so the server must not send it.

## Rules

1. A solid must never have a `velocity`: having a velocity is what makes an entity an actor.
2. A solid must be thicker than `max_fall_speed * dt` (3000 px/s at 60 Hz = 50 px with the defaults), otherwise fast actors can cross it.
3. `grounded` is recomputed every tick by the collision systems. Do not write it.
4. An entity with `collider` and `velocity` but **no** `grounded` is moved by no system. Give moving bodies `grounded`, or drop their `collider` (free mover).
5. `touches.victims` lists the ids of **all** entities with a `collider` overlapped by the `hit_box`, in ascending order, **solids and platforms included**. The attacker itself and its `owner` are excluded. It is rebuilt every tick and has **no memory** of previous hits: game logic must filter the targets (e.g. keep entities with `lives`) and avoid hitting the same target on every tick.
6. A `hit_box` does not follow its owner by itself: game logic updates its position.
7. `lifetime_system` runs **after** `hit_report_system`, decrements `lifetime` and then tests it. An entity whose lifetime ends during a tick is still reported once in that tick, and destroyed after it.
8. To destroy entities while iterating, use `kill_entity_later` (or `lifetime`).
9. `gravity_scale` is a multiplier (usually `1`), not the acceleration: the value comes from `physics_config.gravity`.
10. Teleporting or respawning an entity: set `previous_position.initialized = false`, or it is drawn sliding for one frame.

## Known limitations

- No friction on the ground: a character hit while standing still on the ground and slower than `run_speed` stops quickly.
- `hit_report_system` also reports solids and platforms: the combat code must filter them.
- `hit_box` still carries damage and knockback fields (game data).
