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
| `include/engine/render/camera.hpp`, `src/engine/render/camera.cpp` | dynamic camera (see `camera.md`) |

## Components

| Component | Fields | Meaning |
|-----------|--------|---------|
| `sprite` | `texture_id`, `source` (rect in the texture), `display_size`, `color` (RGBA), `layer`, `visible` | How the entity looks |
| `previous_position` | `p`, `initialized` | Position at the previous tick, used for interpolation |

An entity is drawn if it has `position` **and** `sprite` and `sprite.visible` is true.
`previous_position` is optional, but its array must be registered (`register_engine_components` does it).
A negative `display_size.x` mirrors the sprite horizontally.

## The contract

```cpp
struct draw_item {
    vec2 position;          // already interpolated, world units (pixels)
    component::sprite sprite;
};

auto build_draw_list(registry const &reg, float alpha) -> std::vector<draw_item>;
```

- Items are sorted by `sprite.layer` (ascending). Same layer: order of entity ids.
- The registry is read-only: building the list changes nothing.
- `position` is final, in world coordinates. **Do not interpolate or offset it again.** The camera (`camera.md`) is applied by the client as a view.

## Usage in the client

The client keeps a mirror of the world in a registry (`World`), updates it with every snapshot, and draws once per frame:

```cpp
auto const items = build_draw_list(reg, alpha);   // alpha: progress between two snapshots

window.setView(camera_view);                      // from engine::target_camera / update_camera
for (auto const &item : items) {
    draw(window, item);                           // the ONLY draw function
}
window.setView(hud_view);                         // then the HUD, outside the draw list
```

The single `draw` function translates the item into SFML (`World::drawItems` in the client):

```cpp
sf::Sprite s(texture_of(item.sprite.texture_id)); // id -> sf::Texture
s.setTextureRect({/* item.sprite.source */});
s.setPosition({item.position.x, item.position.y});
s.setScale(/* display_size / source.size */);
s.setColor({item.sprite.color.r, item.sprite.color.g, item.sprite.color.b, item.sprite.color.a});
window.draw(s);
```

Textures: the table `texture_id -> sf::Texture` is client-side. Its ids come from the asset table (`assets.md`), id 0 and unknown ids fall back to a placeholder.

## Rules for the creator of an entity

1. Give every visible entity a `sprite` (and optionally `previous_position`).
2. Never write a type-specific draw function: the look is in the `sprite`.
3. To hide an entity, set `sprite.visible = false`. Do not skip it in the renderer.

## Layers

Lower layers are drawn first (behind). The convention is kept in one place, the client's `World.hpp`: platform 1, rock 2, projectile 3, player 4. The HUD is not part of the draw list.

## Interpolation

Physics runs at a fixed rate (60 Hz) while the screen refreshes at its own rate.
`alpha` (0 to 1) is how far we are between two states:

- `alpha = 0`: previous position
- `alpha = 1`: current position

On the server side of the engine, `snapshot_system` copies `position` to `previous_position` once per tick, before the other systems move the entity. The client does **not** predict: it does not run the physics, so it sets `previous_position` itself when a snapshot arrives (previous = old position, position = new one) and computes `alpha` from the time since that snapshot.

### Creation, respawn, teleport

A new `previous_position` has `initialized = false`. While it is false, the entity is
drawn at its raw position (no slide from the origin).

When you **teleport or respawn** an entity, set `previous_position.initialized = false`
(or set `p = position`). Otherwise it is drawn sliding across the screen for one frame. The client treats a jump larger than `TELEPORT_DISTANCE` between two snapshots as a teleport.

## Current state

The engine owns the **description** of the frame (sprites, layers, interpolation, camera). The conversion of a `draw_item` into SFML calls and the texture table are written in the client (`World::drawItems`): `engine_render` only links SFML and carries no code yet. The engine has no particle system or UI element.

## Testing

`tests/test_renderer.cpp` runs without a window. It checks: single item, interpolation
at alpha 0 / 0.5 / 1, missing `previous_position`, exclusions (no sprite, invisible, killed),
layer ordering and the snapshot system. Remember `previous_position{p, true}` to test an interpolation: with `initialized = false` the raw position is drawn.

## Rules

- No SFML type in `include/engine/render/`.
- The renderer reads `draw_item` only. It never reads the registry.
- Networking never touches the registry from the render side: the client applies
  received state to the registry in the game loop, then builds the list.
