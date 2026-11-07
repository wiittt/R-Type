# Asset table

`engine/assets/asset_table.hpp`. Single source of truth for asset names, ids and paths. The server and the client read the **same** `assets` section of the config, so ids can never diverge.

```json
"assets": { "textures": [
    { "name": "bababoy", "id": 1, "path": "assets/sprites/bababoy.png" }
] }
```

Rules: `id` is a positive integer, unique, and never reused or renumbered (it travels in packets). `0` is reserved for the placeholder texture. Names and ids must be unique, otherwise loading fails with a clear error.

| API | Role |
| --- | --- |
| `asset_table::id_of(name)` | Name to id. Unknown name gives `PLACEHOLDER_ASSET_ID`. |
| `asset_table::find(id)` | `asset_entry const *` (name, id, path), or `nullptr` if unknown. |
| `asset_table::entries()` | All entries, to preload at startup. |

## Server

Use ids only: `sprite.texture_id = cfg.assets.id_of("rock");`. Never loads a file.

## Client

At startup, load one `sf::Texture` per entry into a map keyed by id, plus a placeholder (id 0). When drawing, use `find` on the received id and fall back to the placeholder if it is `nullptr`. An unknown id must never crash the client.
