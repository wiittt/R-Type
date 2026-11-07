# Dynamic camera

Pure maths (no SFML), in `engine/render/camera.hpp`. The engine computes the view, the client applies it.

## API

| Function | Role |
| --- | --- |
| `engine::target_camera(boxes, config)` | Frames the given world-space boxes (`engine::aabb`). Returns `std::nullopt` if the list is empty. |
| `engine::update_camera(current, target, follow_speed, dt)` | Moves `current` toward `target`. Frame-rate independent (`1 - exp(-speed * dt)`), never overshoots. |

`engine::camera` is `{center, size}` in world pixels. `size` keeps a constant aspect ratio.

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

Once at startup: `engine_config cfg = config_loader::load_config(path);` and a `engine::camera current` (start from the first target).

Every frame:

```cpp
std::vector<engine::aabb> boxes;
for (auto const &p : alive_players)              // not eliminated
    boxes.push_back({p.pos, p.pos + p.size});    // world pixels

if (auto target = engine::target_camera(boxes, cfg.camera))
    current = engine::update_camera(current, *target, cfg.camera.follow_speed, dt);

window.setView(sf::View({current.center.x, current.center.y},
                        {current.size.x, current.size.y}));
// draw the world here, then window.setView(hudView(...)) for the HUD
```

Notes:

- Draw the HUD with its own fixed view, after the world.
- If the window ratio differs from `aspect`, set `camera.aspect` to the window ratio (or use a letterboxed viewport).
- The background must cover the maximum zoom-out (`max_width`).
- The server needs nothing: the camera is a display concern.
