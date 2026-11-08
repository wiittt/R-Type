# Architecture

The rule: **the game depends on the engine, never the other way round.**
The engine knows nothing about players, lives, damage or Smash rules.
Why the engine is built this way: [Technical choices](TechnicalChoices.md).

```mermaid
flowchart TB
    subgraph apps[Executables]
        S[r-type_server]
        C[r-type_client]
    end
    G[smash_game: game components, input system, registration, items]
    P[smash_protocol: opcodes, snapshot]
    subgraph engine[Engine]
        N[engine_network: Asio]
        R[engine_render: SFML]
        K[engine_core: ECS, physics, config, draw list]
    end
    S --> G
    S --> P
    S --> N
    C --> G
    C --> P
    C --> N
    C --> R
    G --> K
    P --> N
    N --> K
    R --> K
```

| Target | Contains | Depends on |
| -------- | ---------- | ------------ |
| `engine_core` | registry, sparse_array, zipper, timer, physics systems, config loader, draw list | nothing (nlohmann_json is private) |
| `engine_network` | Asio encapsulation, packets | `engine_core`, Asio |
| `engine_render` | SFML encapsulation (client) | `engine_core`, SFML |
| `smash_game` | game components, `input_system`, registration, match rules file ([Rules](../Server/Rules.md)), items ([Items](Items.md)) | `engine_core` (nlohmann_json is private) |

Build only what you need: `cmake -DBUILD_CLIENT=OFF ..` builds the server without SFML.

## Components

| Where | Components |
| ------- | ------------ |
| `engine/components/components.hpp` | `position`, `velocity`, `gravity_scale`, `grounded`, `collider`, `solid`, `one_way`, `drop_through`, `hit_box`, `owner`, `touches`, `lifetime` |
| `engine/render/render_components.hpp` | `sprite`, `previous_position` |
| `components/components.hpp` (game) | `state`, `lives`, `damage`, `arena_bounds`, `input_actions`, `move_stats`, `jump_state` |

`components/components.hpp` includes the engine headers, so game code can include that single file.

## Registration and tick order

| Function | Layer | Does |
| ---------- | ------- | ------ |
| `register_engine_components` | engine | registers the generic components |
| `register_snapshot_system` | engine | `position` -> `previous_position`, once per tick |
| `register_engine_systems` | engine | gravity, collisions, position, hit report, lifetime |
| `register_components` | game | engine components + game components |
| `register_physics_systems` | game | snapshot, **input**, **drop input**, then the engine systems |

Systems run in the order they are added. The order of `register_physics_systems` is:

1. snapshot (must run before anything moves an entity)
2. input (horizontal velocity, jumps, short hop, fast fall)
3. drop input ("down" on the ground starts a drop-through)
4. drop_through (timer countdown)
5. gravity
6. move and collide (solids)
7. one-way platforms
8. position (entities without a collider)
9. hit report
10. lifetime

Game systems (combat, rocks, rounds) are added **after** `register_physics_systems`.

## Horizontal movement and knockback

`input_system` never sets the horizontal velocity directly: it moves it toward the wanted speed.

| Situation | Rate used |
|-----------|-----------|
| Player controls (on the ground, or pressing a direction) | `move_stats.accel` (very high: run speed in one tick) |
| Launched (`|vel.x| > run_speed`), gliding in the air without input, or in `HIT` | `move_stats.drag` (1200 px/s² by default) |
| `SHIELD`, `ATTACK`, or `SPECIAL_ATTACK` on the ground | none: the horizontal velocity is set to 0, so an attack started while running does not slide |
| `SPECIAL_ATTACK` in the air | as when the player controls: a shot in the air does not stop the character |

So a knockback fades along a smooth curve instead of stopping dead. Tune `drag` for the feel
(lower = longer slide). In `HIT` the player has no control: only the drag applies.

## One-way platforms

A platform is an entity with `position`, `collider` and `one_way` (no `solid`).

- It blocks an entity only if the entity is **falling** and its feet were **above the top** at the start of the tick.
- Jumping up through it from below is free.
- To drop down, the game gives the player a `drop_through` component. Pressing "down" on the ground sets
  `drop_through.time_left` (0.2 s by default): during that time one-way platforms are ignored.

## Adding a component or a system

1. Is it useful to any game? Put it in `engine/components/`. Otherwise in `components/`.
2. Register it in `register_engine_components` or `register_components`.
3. A game system goes in `src/game/` and is added in `register_physics_systems` (or after it).

## Tests

- `tests/test_engine_standalone.cpp`: only `engine/` headers are visible. It must always compile without `components/` and `game/`.
- `tests/test_game_registration.cpp`: the game layer and the system order.

## Known debt

- `hit_box` still carries `base_damage`, `base_knockback` and `knockback_scale`. These are game data and should move to a game component (the engine keeps the zone: `size`, `offset`).
- `engine_render` has no source yet: the renderer is still in the client.
