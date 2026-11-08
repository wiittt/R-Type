# Dynamic camera

Pure maths (no SFML), in `engine/render/camera.hpp`. The engine computes the view, the client applies it.

## API

| Function | Role |
| --- | --- |
| `engine::target_camera(boxes, config)` | Frames the given world-space boxes (`engine::aabb`). Returns `std::nullopt` if the list is empty. |
| `engine::update_camera(current, target, follow_speed, dt)` | Moves `current` toward `target`. Frame-rate independent (`1 - exp(-speed * dt)`), never overshoots. |
| `engine::add_shake(state, amount)` | Adds trauma (0 to 1, cumulative, capped at 1). |
| `engine::update_shake(state, config, dt)` | Advances the shake time and lowers the trauma (`decay` per second). Call every frame. |
| `engine::shake_offset(state, config, camera)` | World-space offset to add to `camera.center`. |

`engine::camera` is `{center, size}` in world pixels. `size` keeps a constant aspect ratio.

## Screen shake

Pure maths too, deterministic (no random numbers). The amplitude follows `trauma²`: small hits stay discreet, big ones shake hard. The offset is scaled by the zoom (`camera.size.x / reference_width`), so the shake looks the same on screen near or far.

`engine::shake_config` (code defaults, not in the config file yet):

| Field | Default | Meaning |
| --- | --- | --- |
| `max_offset` | 24 | px at trauma 1, at `reference_width` |
| `decay` | 1.5 | trauma lost per second |
| `frequency` | 40 | rad/s of the oscillation |
| `reference_width` | 800 | visible width where `max_offset` is exact |

Suggested trauma: hit 0.3, strong or charged hit 0.6, KO 1.0.

## Config

Section `camera` of the config file. Every key is optional.

| Key | Default | Meaning |
| --- | --- | --- |
| `margin` | 150 | px added around the players' bounding box |
| `min_width` | 800 | narrowest visible width (max zoom in) |
| `max_width` | 3200 | widest visible width (max zoom out) |
| `aspect` | 16/9 | width / height, constant |
| `follow_speed` | 6 | 1/s, higher = snappier |

## Client integration

Once at startup: `engine_config cfg = config_loader::load_config(path);`, an `engine::camera current` (start from the first target) and an `engine::shake_state shake` with its `engine::shake_config shake_cfg`. On a hit or a KO: `engine::add_shake(shake, amount)`. Apply the shake offset only to the view, never to `current` (the camera must not drift).

Every frame:

```cpp
std::vector<engine::aabb> boxes;
for (auto const &p : alive_players)              // not eliminated
    boxes.push_back({p.pos, p.pos + p.size});    // world pixels

if (auto target = engine::target_camera(boxes, cfg.camera))
    current = engine::update_camera(current, *target, cfg.camera.follow_speed, dt);

engine::update_shake(shake, shake_cfg, dt);
auto const shaken = current.center + engine::shake_offset(shake, shake_cfg, current);

window.setView(sf::View({shaken.x, shaken.y},
                        {current.size.x, current.size.y}));
// draw the world here, then window.setView(hudView(...)) for the HUD
```

Notes:

- Draw the HUD with its own fixed view, after the world.
- If the window ratio differs from `aspect`, set `camera.aspect` to the window ratio (or use a letterboxed viewport).
- The background must cover the maximum zoom-out (`max_width`).
- The server needs nothing: the camera is a display concern.
