# ECS API

Header-only Entity-Component-System used by the engine. Location: `include/engine/ecs/`. No dependency on SFML or networking.

| Header | Provides |
| --- | --- |
| `sparse_array.hpp` | `sparse_array<T>`: per-component storage, one optional slot per entity ID |
| `registry.hpp` | `entity_t`, `registry`: entities, components, systems |
| `zipper_iterator.hpp` | `zipper`, `indexed_zipper`: iterate entities that own several components |
| `timer.hpp` | `fixed_timestep`: fixed-rate tick loop helper (client **and** server) |

## Concepts

- **Entity**: an opaque ID (`entity_t`). Only the registry can create one. It converts implicitly to `std::size_t`.
- **Component**: a plain `struct` holding data only. No logic, no SFML types.
- **System**: a free function or lambda. It receives the registry, then the component arrays it asked for.

## How to use

```cpp
#include <engine/ecs/registry.hpp>
#include <engine/ecs/zipper_iterator.hpp>
#include <engine/ecs/timer.hpp>

struct position { float x, y; };
struct velocity { float vx, vy; };

// Registry first, then the arrays requested in add_system (const& = read-only).
void movement(registry &r, sparse_array<position> &pos, sparse_array<velocity> const &vel)
{
    for (auto &&[p, v] : zipper(pos, vel)) {   // check for entities with both components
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
    r.add_component(e, position{0.f, 0.f});
    r.add_component(e, velocity{50.f, 0.f});

    r.add_system<position, velocity>(movement);

    fixed_timestep timer(60.0);
    while (1) {
        for (int i = 0, n = timer.advance(); i < n; ++i)
            r.run_systems(static_cast<float>(timer.dt()));   // game logic, fixed rate
        r.run_render_systems();                              // once per frame
        timer.sleep();
    }
}
```

## `registry`

| Method | Description |
| --- | --- |
| `spawn_entity()` | New entity. Reuses the ID of a killed entity when available |
| `entity_from_index(idx)` | Build a handle from a raw ID (e.g. received from the network) |
| `kill_entity(e)` | Removes all its components and frees its ID. No-op if already dead |
| `register_component<T>()` | Creates the array for `T`. Safe to call twice |
| `get_components<T>()` | Returns the `sparse_array<T>`. Throws `std::out_of_range` if not registered |
| `add_component(e, value)` | Copies or moves `value` into `e` |
| `emplace_component<T>(e, args...)` | Builds `T` in place by calling its **constructor** |
| `remove_component<T>(e)` | Removes `T` from `e` |
| `add_system<Cs...>(f)` | Registers an update system. `f(registry&, sparse_array<Cs>&...)` |
| `add_render_system<Cs...>(f)` | Same signature, run by `run_render_systems()` |
| `run_systems(dt)` | Runs update systems in registration order, stores `dt` |
| `run_render_systems()` | Runs render systems in registration order |
| `dt()` | Delta time given to the last `run_systems` |

## `sparse_array<T>`

Holds a `std::optional<T>` per entity ID. An empty slot means "this entity has no `T`".
`operator[]`, `size()`, `begin()/end()`, `insert_at`, `emplace_at`, `erase`,
`get_index(ref)` (returns `size()` if the reference is not in the array).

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
| `fixed_timestep(rate, max_steps)` | Tick rate in Hz (default 60), cap on catch-up steps per frame (default 5) |
| `advance()` | Number of fixed ticks to run now |
| `dt()` | Duration of one tick in seconds |
| `alpha()` | Progress between two ticks (for render interpolation) |
| `sleep()` | Sleeps until the next tick is due. |

## Rules

1. Register every component type before using it.
2. Systems run in registration order: register input, then physics, then gameplay.
3. The registry is **not thread-safe**. One thread (the game loop) owns it; other threads send it messages through a thread-safe queue.
4. Use the _later functions inside of a zipper_loop to avoid unexpected behavior.

    ```cpp
    void add_component_later(entity_t const &to, Component &&c) //add a component in queue
    ```

5. IDs are reused after `kill_entity`. Never keep an `entity_t` after killing it.
6. `emplace_component` calls a constructor. Plain aggregates need C++20, otherwise use `add_component(e, T{...})`.
7. Components stay free of SFML types. Only the render and input modules include SFML.

## Known limitations

- No deferred command queue yet (see rule 4).
- Render systems do not receive `alpha` yet.
- Entity handles carry no generation counter, so stale handles are not detected.
