# ECS API

Entity-Component-System used by the engine. Location: `include/engine/ecs/`. No dependency on SFML or networking.

Templates live in headers: `sparse_array` and `zipper_iterator` declare their API in the `.hpp` and define it in a `.tpp` included at the end of the header. Non-template code (`registry`, `fixed_timestep`) is compiled from `src/engine/ecs/`.

| Header | Provides |
| --- | --- |
| `sparse_array.hpp` | `sparse_array<T>`: per-component storage, one optional slot per entity ID |
| `registry.hpp` | `entity_t`, `registry`: entities, components, systems, resources |
| `resources.hpp` | `resources`: one object per type, owned by the registry |
| `zipper_iterator.hpp` | `zipper`, `indexed_zipper`: iterate entities that own several components |
| `timer.hpp` | `fixed_timestep`: fixed-rate tick loop helper (client **and** server) |

## Concepts

- **Entity**: an opaque ID (`entity_t`). Only the registry can create one. It converts implicitly to `std::size_t`.
- **Component**: a plain `struct` holding data only. No logic, no SFML types.
- **System**: a free function or lambda. It receives the registry, then the component arrays it asked for.
- **Resource**: a single object per type, shared by all systems and not attached to an entity (physics config, explosion log, network queue).

## How to use

```cpp
#include "engine/ecs/registry.hpp"
#include "engine/ecs/zipper_iterator.hpp"
#include "engine/ecs/timer.hpp"

struct position { float x, y; };
struct velocity { float vx, vy; };

// Registry first, then the arrays requested in add_system (const& = read-only).
void movement(registry &r, sparse_array<position> &pos, sparse_array<velocity> const &vel)
{
    for (auto &&[p, v] : zipper(pos, vel)) {   // only entities with both components
        p.x += v.vx * r.dt();
        p.y += v.vy * r.dt();
    }
}

int main()
{
    registry r;
    r.register_component<position>();
    r.register_component<velocity>();

    entity_t e = r.spawn_entity();
    r.add_component(e, position{0.F, 0.F});
    r.add_component(e, velocity{50.F, 0.F});

    r.add_system<position, velocity>(movement);

    fixed_timestep timer;   // 60 Hz, at most 5 catch-up ticks per frame
    while (true) {
        for (int i = 0, n = timer.advance(); i < n; ++i) {
            r.run_systems(static_cast<float>(timer.dt()));       // game logic, fixed rate
        }
        r.run_render_systems(static_cast<float>(timer.alpha())); // once per frame (client)
        timer.sleep();
    }
}
```

## `registry`

| Method | Description |
| --- | --- |
| `spawn_entity()` | New entity. Reuses the ID of a killed entity when available |
| `entity_from_index(idx)` | Static. Builds a handle from a raw ID (e.g. received from the network) |
| `is_alive(e)` | True if the ID is currently in use |
| `kill_entity(e)` | Removes all its components and frees its ID. No-op if already dead |
| `register_component<T>()` | Creates the array for `T`. Safe to call twice |
| `get_components<T>()` | Returns the `sparse_array<T>`. Throws `std::runtime_error` if `T` was not registered |
| `add_component(e, value)` | Copies or moves `value` into `e` |
| `emplace_component<T>(e, args...)` | Builds `T` in place by calling its **constructor** |
| `remove_component<T>(e)` | Removes `T` from `e` |
| `add_component_later(e, value)` | Queues `add_component` (skipped if `e` is dead when applied) |
| `remove_component_later<T>(e)` | Queues `remove_component` |
| `kill_entity_later(e)` | Queues `kill_entity` |
| `apply_commands()` | Runs the queued commands. Called automatically after each system |
| `add_system<Cs...>(f)` | Registers an update system. `f(registry&, sparse_array<Cs>&...)` |
| `add_render_system<Cs...>(f)` | Same signature, run by `run_render_systems(alpha)` |
| `run_systems(dt)` | Runs update systems in registration order, stores `dt` (0 while frozen) |
| `freeze(seconds)` | Hitstop: for that duration `run_systems` still runs but `dt()` is 0. Keeps the longest of several calls |
| `frozen()` | True while a freeze is active |
| `run_render_systems(alpha)` | Runs render systems in registration order, stores `alpha` |
| `dt()` / `alpha()` | Delta time of the last `run_systems` (0 during a freeze) / interpolation factor of the last `run_render_systems` |
| `set_resource<T>(args...)` | Builds a `T` in place and stores it. Returns `T&` |
| `get_resource<T>()` | Returns `T&`. Throws `std::out_of_range` if absent |
| `has_resource<T>()` | True if a `T` is stored |
| `remove_resource<T>()` | Destroys the stored `T`. No-op if absent |

## Errors

| Call | Exception |
| --- | --- |
| `get_components<T>()`, `add_component` on an unregistered `T` | `std::runtime_error` ("Component array not found") |
| `get_resource<T>()` when `T` is absent | `std::out_of_range` ("Resource not found") |

A system that reads a resource (e.g. `gravity_system` reads `physics_config`) needs it to exist: `register_engine_systems` creates it if it is missing; in a test that registers systems by hand, call `set_resource` first.

## Resources

```cpp
struct camera_state { float x = 0.F; float y = 0.F; };

r.set_resource<camera_state>();                 // create it
r.get_resource<camera_state>().x = 3.F;         // any system can read or write it
if (r.has_resource<camera_state>()) { /* ... */ }
```

- One object per type. A second `set_resource<T>` **replaces** the first: references to the old object become invalid.
- Non-copyable types (window, socket) are allowed: the object is built in place.
- Fetch a resource once at the top of a system, not once per entity (each call is a hash lookup).
- The registry is single-threaded. A resource shared with another thread (e.g. the network queue) must protect itself with its own mutex.

## `sparse_array<T>`

Holds a `std::optional<T>` per entity ID. An empty slot means "this entity has no `T`".
`operator[]`, `size()`, `begin()/end()`, `insert_at`, `emplace_at`, `erase`,
`get_index(ref)` (returns `size()` if the reference is not in the array).
The array can be shorter than an entity ID: test `idx < array.size()` before reading an optional component by index.

## `zipper` / `indexed_zipper`

Range-for over entities that own **all** the given arrays; others are skipped.
Pass an array as `const` to get `const` references.

```cpp
for (auto &&[p, v] : zipper(positions, velocities)) { /* p, v are references */ }
for (auto &&[id, p, v] : indexed_zipper(positions, velocities)) { /* id = entity index */ }
```

## `fixed_timestep`

| Method | Description |
| --- | --- |
| `fixed_timestep(tick_rate{hz}, max_steps{n})` | Tick rate in Hz (default 60), cap on catch-up ticks per frame (default 5) |
| `advance()` | Number of fixed ticks to run now (a frame longer than 0.25 s is clamped) |
| `dt()` | Duration of one tick in seconds |
| `alpha()` | Progress between two ticks, in [0, 1) (render interpolation) |
| `sleep()` | Sleeps until the next tick is due |

## Rules

1. Register every component type before using it.
2. Systems run in registration order: input, then physics, then gameplay.
3. The registry is **not thread-safe**. One thread (the game loop) owns it; other threads send it messages through a thread-safe queue.
4. Never add or remove components, or kill entities, inside a zipper loop: use the `_later` functions. `spawn_entity` is safe in a loop, but give the new entity its components with `add_component_later`.
5. IDs are reused after `kill_entity`. Never keep an `entity_t` after killing it.
6. `emplace_component` calls a constructor. Plain aggregates need C++20, otherwise use `add_component(e, T{...})`.
7. Components stay free of SFML types. Only the render and input modules include SFML.
8. A template definition must stay visible to every file that uses it: put it in the `.hpp` or in the `.tpp` included by the `.hpp`, never in a `.cpp`.

## Known limitations

- Entity handles carry no generation counter, so a stale handle to a recycled ID is not detected (`is_alive` returns true for the new entity).
- The registry is single-threaded.
