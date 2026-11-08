# Engine configuration

Tunable values are read from a JSON file instead of being hard-coded. Module: `include/engine/config/config_loader.hpp`, sources in `src/engine/config/`.
The JSON library (`nlohmann_json`, installed with Conan) is used by the loader `.cpp` files only: `json_helpers.hpp` includes it, no other engine header does.

## File format (`config/engine.json`)

```json
{
  "physics": { "gravity": 2000, "max_fall_speed": 3000 },
  "camera": { "margin": 150, "follow_speed": 6 },
  "input_bindings": { "left": "Q", "right": "D", "jump": "Space" },
  "assets": { "textures": [ { "name": "rock", "id": 1, "path": "assets/sprites/rock.png" } ] }
}
```

| Section | Field | Type | Default | Constraint |
| --- | --- | --- | --- | --- |
| `physics` | `gravity` | number (px/s²) | 2000 | >= 0 |
| `physics` | `max_fall_speed` | number (px/s) | 3000 | > 0 |
| `camera` | `margin` | number (px) | 150 | >= 0 |
| `camera` | `min_width`, `max_width` | number (px) | 800, 3200 | `min_width` > 0, `max_width` >= `min_width` |
| `camera` | `aspect` | number | 16/9 | > 0 |
| `camera` | `follow_speed` | number (1/s) | 6 | > 0 |
| `input_bindings` | `left`, `right`, `down`, `jump`, `attack`, `special`, `shield` | key name (string) | none (the client keeps its defaults) | non-empty string |
| `assets` | `textures` | array of `{name, id, path}` | empty | `id` > 0 (0 is the placeholder), names and ids unique, `path` not empty |

Key names are plain text: the engine does not know SFML, the client converts them. See `camera.md` and `assets.md` for the meaning of the camera and asset sections.

## Rules

- A missing section or field keeps its default value.
- An unknown section or field is an **error** (a typo is never ignored silently).
- A wrong type, an out-of-range or a non-finite value is an error whose message names the key, prefixed by the section: `Failed to parse camera config: margin must be >= 0`.
- A missing file or malformed JSON is an error naming the path or the syntax problem.
- Every error is a `std::runtime_error`. Load the config at startup and stop on error.

## Usage

```cpp
auto cfg = config_loader::load_config("config/engine.json");

registry r;
r.set_resource<physics_config>(cfg.physics);   // before register_physics_systems
register_components(r);
register_physics_systems(r);
```

`config_loader::parse_config(text)` parses a string instead of a file (used by the tests).
Each section is a plain struct (`physics_config`, `engine::camera_config`, `input_bindings_config`, `engine::asset_table`) in `engine_config`. Physics is also a registry resource, so systems read it with `r.get_resource<physics_config>()`.

Who loads what: the **server** runs the physics, so it must load `physics`; the **client** loads `camera`, `input_bindings` and `assets`. Both should read the same file so the `assets` ids always match.

## Other configuration files

They belong to the game layer, not to `engine_config`, and have their own loaders with the same rules (unknown key, wrong type and out-of-range value are errors).

| File | Loader | Content |
| --- | --- | --- |
| `config/rules.json` | `rules_loader` | `gravity`, `mode` (`lives` or `timer`), `lives`, `time_limit` |
| `config/items.json` | `items_loader` | item spawn settings and definitions (see `docs/Game/items.md`) |

## Shared helpers

`include/engine/config/json_helpers.hpp` (namespace `engine::json_util`): `read_float`, `read_int`, `read_string`, `check_section` (an object, known fields only) and `parse_section` (prefixes errors with the section name). Use them in every loader so messages stay the same.

## Adding a section

1. Define its struct with the default values in its module header, and add a field to `engine_config`.
2. Write `xxx_from_json(json const &)` in `config_loader.cpp` with the helpers: reject unknown keys, validate every value.
3. Add one line to the `SECTIONS` table in `config_loader.cpp`.
4. Add tests in `tests/test_config_section.cpp` and a row to the table above.
