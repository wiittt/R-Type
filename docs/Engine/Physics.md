# Physics and gameplay components

Engine-level physics and collision reporting, built on the ECS (see `ecs.md`).
No dependency on SFML or networking: the same code runs on the server and the client.

## Conventions

- Units: position in **pixels**, velocity in **px/s**, acceleration in **px/s²**, time in **seconds**.
- The Y axis points **down**. A position is the **top-left corner** of the body.
- A `collider` / `hit_box` rectangle is `position + offset`, of size `size`.
- Two rectangles that only share an edge do **not** overlap.

## Setup (server and client)

```cpp
registry r;
register_components(r);       // all components of the catalog (see components.md)
register_physics_systems(r);  // engine systems, in the right order
// game systems (combat, rounds...) are added AFTER this call
```

Then run `r.run_systems(dt)` at a fixed rate (`fixed_timestep`).

`register_physics_systems` stores a default `physics_config` resource if none exists. To use values from a file, set the resource **before** this call (see `config.md`).

## Systems (execution order)

| # | System | Reads | Writes |
| --- | --- | --- | --- |
| 1 | `input_system` | `input_actions`, `move_stats`, `state`, `grounded` | `velocity` (x, and jump impulse on y) |
| 2 | `gravity_system` | `gravity_scale`, resource `physics_config` | `velocity.y` (capped by `max_fall_speed`) |
| 3 | `move_and_collide_system` | `collider`, `solid` | `position`, `velocity`, `grounded` |
| 4 | `position_system` | `velocity` | `position` (only entities **without** `collider`) |
| 5 | `lifetime_system` | `lifetime` | destroys the entity at zero (deferred) |
| 6 | `hit_report_system` | `position`, `hit_box`, `collider`, `owner` | `touches` |

## Which components make an entity

| Kind | Components |
| --- | --- |
| **Solid** (floor, wall) | `position`, `collider`, `solid` (and **no** `velocity`) |
| **Actor** (player) | `position`, `velocity`, `collider`, `grounded`, `gravity_scale` (+ `input_actions`, `move_stats`, `state` if player controlled) |
| **Free mover** (projectile, rock) | `position`, `velocity` (+ `gravity_scale`), **no** `collider` |
| **Attack** | `position`, `hit_box`, `touches` (+ `owner`, `lifetime`, `velocity` for a projectile) |

## Rules

1. A solid must never have a `velocity`: having a velocity is what makes an entity an actor.
2. A solid must be thicker than `max_fall_speed * dt` (3000 px/s at 60 Hz = 50 px with the defaults), otherwise fast actors can cross it.
3. `grounded` is recomputed every tick by `move_and_collide_system`. Do not write it.
4. An entity with `collider` and `velocity` but **no** `grounded` is moved by no system. Give moving bodies `grounded`, or drop their `collider` (free mover).
5. `touches.victims` lists the ids of **all** entities with a `collider` overlapped by the `hit_box`, in ascending order, **solids included**. The attacker itself and its `owner` are excluded. It is rebuilt every tick and has **no memory** of previous hits: game logic must filter the targets (e.g. keep entities with `lives`) and avoid hitting the same target on every tick.
6. A `hit_box` does not follow its owner by itself: game logic updates its position.
7. `lifetime` is in seconds and is tested **before** it is decremented, so an entity with any positive `lifetime` takes part in at least one full tick (including `hit_report_system`).
8. To destroy entities while iterating, use `kill_entity_later` (or `lifetime`).

## Not implemented yet

- `one_way` platforms: the component exists but no system uses it.
- `arena_bounds`: no system detects entities leaving the arena yet.
- Camera framing.
