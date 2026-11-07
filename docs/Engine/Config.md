# Engine configuration

Tunable values are read from a JSON file instead of being hard-coded. Module: `include/engine/config/config_loader.hpp`, sources in `src/engine/config/`.
The JSON library (`nlohmann_json`, installed with Conan) is linked by this module only: no other engine header includes it.

## File format

```json
{
  "physics": { "gravity": 2000, "max_fall_speed": 3000 }
}
```

| Section | Field | Type | Default | Constraint |
| --- | --- | --- | --- | --- |
| `physics` | `gravity` | number (px/s²) | 2000 | >= 0 |
| `physics` | `max_fall_speed` | number (px/s) | 3000 | > 0 |

## Rules

- A missing section or field keeps its default value.
- An unknown section or field is an **error** (a typo is never ignored silently).
- A wrong type, an out-of-range or a non-finite value is an error whose message names the key.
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
Each section is a plain struct (e.g. `physics_config`) stored as a registry resource, so systems read it with `r.get_resource<physics_config>()`.

## Adding a section

1. Define its struct with the default values in its module header, and add a field to `engine_config`.
2. Write `xxx_from_json(json const &)` in `config_loader.cpp`: reject unknown keys, validate every value.
3. Add one line to the `SECTIONS` table in `config_loader.cpp`.
4. Add tests in `tests/test_config.cpp` and a row to the table above.
