# Render contract

The engine **describes** what to draw. The renderer **executes** it.

```mermaid
flowchart LR
    A[registry: position, previous_position, sprite] -->|build_draw_list reg, alpha| B[vector of draw_item]
    B -->|one loop| C[SFML renderer]
```

The engine never includes SFML. The renderer never asks what an entity *is*
(player, rock, projectile): it only draws a list of items.

## Files

| File | Role |
| ------ | ------ |
| `include/engine/render/render_components.hpp` | `sprite`, `previous_position` (pure data, no SFML) |
| `include/engine/render/draw_list.hpp` | `draw_item` and `build_draw_list` |
| `src/engine/render/draw_list.cpp` | implementation |

## Components

| Component | Fields | Meaning |
|-----------|--------|---------|
| `sprite` | `texture_id`, `source` (rect in the texture), `display_size`, `color` (RGBA), `layer`, `visible` | How the entity looks |
| `previous_position` | `p`, `initialized` | Position at the previous tick, used for interpolation |

An entity is drawn if it has `position` **and** `sprite` and `sprite.visible` is true.
`previous_position` is optional.

## The contract

```cpp
struct draw_item {
    vec2 position;          // already interpolated, screen units (pixels)
    component::sprite sprite;
};

auto build_draw_list(registry const &reg, float alpha) -> std::vector<draw_item>;
```

- Items are sorted by `sprite.layer` (ascending). Same layer: order of entity ids.
- The registry is read-only: building the list changes nothing.
- `position` is final. **Do not interpolate or offset it again.**

## Usage in the client

Call it once per frame, after the fixed-step ticks:

```cpp
// game loop (simplified)
while (window.isOpen()) {
    timestep.advance(frame_time);
    while (/* pending ticks */) {
        reg.run_systems(timestep.dt());
    }
    auto const items = build_draw_list(reg, timestep.alpha());

    window.clear();
    for (auto const &item : items) {
        draw(window, item);   // the ONLY draw function
    }
    window.display();
}
```

The single `draw` function translates the item into SFML:

```cpp
void draw(sf::RenderWindow &window, draw_item const &item)
{
    sf::Sprite s(textures.get(item.sprite.texture_id)); // id -> sf::Texture
    s.setTextureRect({/* item.sprite.source */});
    s.setPosition({item.position.x, item.position.y});
    s.setScale(/* display_size / source.size */);
    s.setColor({item.sprite.color.r, item.sprite.color.g,
                item.sprite.color.b, item.sprite.color.a});
    window.draw(s);
}
```

`textures` is a client-side table `texture_id -> sf::Texture`, filled at startup.

## Migrating from per-type drawing

| Before | After |
| -------- | ------- |
| `draw_player()`, `draw_rock()`, `draw_projectile()`... | one `draw(window, item)` |
| The client decides what each type looks like | The creator of the entity sets its `sprite` |
| Sorting done by hand | `sprite.layer` |
| Position smoothing in the client | done by `build_draw_list` |

Checklist:

1. Whoever creates an entity gives it a `sprite` (and optionally `previous_position`).
2. Delete every type-specific draw function.
3. Fill the `texture_id -> sf::Texture` table at startup.
4. Draw only the list returned by `build_draw_list`.

To hide an entity, set `sprite.visible = false`. Do not skip it in the renderer.

## Layers

Lower layers are drawn first (behind). Agree on a convention and keep it in one place,
for example: `0` background, `10` arena and platforms, `20` characters, `30` effects, `100` HUD.

## Interpolation

Physics runs at a fixed rate (60 Hz) while the screen refreshes at its own rate.
`alpha` (0 to 1) is how far we are between two ticks:

- `alpha = 0`: previous position
- `alpha = 1`: current position

`snapshot_system` copies `position` to `previous_position` once per tick, before the
other systems move the entity.

### Creation, respawn, teleport

A new `previous_position` has `initialized = false`. While it is false, the entity is
drawn at its raw position (no slide from the origin). The first snapshot sets it to true.

When you **teleport or respawn** an entity, set `previous_position.initialized = false`
(or set `p = position`). Otherwise it is drawn sliding across the screen for one frame.

## Testing

`tests/test_draw_list.cpp` runs without a window. It checks: single item, interpolation
at alpha 0 / 0.5 / 1, missing `previous_position`, exclusions (no sprite, invisible, killed),
layer ordering, snapshot system, and drawing a freshly created entity.

## Rules

- No SFML type in `include/engine/render/`.
- The renderer reads `draw_item` only. It never reads the registry.
- Networking never touches the registry from the render side: the client applies
  received state to the registry in the game loop, then builds the list.
