# Items (powerups)

Game layer (`src/game`), not the engine: effects are game rules. Config in `config/items.json`.

## Config

```json
{ "spawn": { "interval_min": 10, "interval_max": 20, "max_active": 2, "lifetime": 15 },
  "items": [
    { "name": "heal",  "effect": "heal",  "value": 30, "texture": "heal_texture", "weight": 2 },
    { "name": "speed", "effect": "speed", "value": 1.5, "duration": 8, "texture": "speed_texture" } ] }
```

| Field | Meaning |
| --- | --- |
| `effect` | `heal` (removes `value` % of damage), `speed` or `jump` (multiplier `value` > 1 for `duration` s), `bomb` (see below) |
| `texture` | name in the asset table (empty = plain rectangle) |
| `width`, `height`, `weight` | size in px (default 30), relative spawn probability (default 1) |

Any unknown field, wrong type or out-of-range value makes `items_loader::load_items` throw an error naming the key. An empty `items` list disables items.

## How it works

- `item_spawner` creates one item at a random interval (seeded RNG) at a random x, with at most `max_active` at once. Items fall with the normal physics and disappear after `lifetime`.
- `pickup_system` (registered by `register_physics_systems`): a living player overlapping an item takes it; the item is destroyed and the effect applied. A second pickup of the same boost refreshes it.
- `boost_system` counts boosts down; `input_system` multiplies run/jump speed while a boost is active.

## Server

Done in [HandleItems.cpp](../../src/server/smash/HandleItems.cpp). The command line is in [Match rules](../Server/Rules.md#starting-the-server).

| When | What the server does |
| --- | --- |
| Start | Reads `config/items.json`, or the file given as 3rd argument. No file: no items |
| Every tick of a fight | `item_spawner::update`: new items above the stage (`ITEM_SPAWN_Y`), anywhere between its two ends |
| ATTACK pressed while idle | `throw_held_item` throws the held bomb. Nothing held: normal attack |
| After the systems | `take_explosions`: each player caught is hit with `hitPlayer`, the KO goes to the thrower |
| KO | The player loses its held item and its boosts |
| End of the match, new match | `item_spawner::clear` |
| SNAPSHOT | `ITEM` entities (`slot` = index in `items.json`), `BOMB` entities (`slot` = thrower) and the `heldItem` of each player. See [Protocol](../Protocol/Protocol.md#entity-type) |

## Client

Load the same `items.json`. For an `ITEM` entity, `items[entity.slot]` gives the texture name; `asset_table::id_of(name)` gives the texture id (placeholder if unknown). Draw a plain rectangle if `texture` is empty.

A `BOMB` entity has no index: draw it with the texture of the `bomb` item. The `heldItem` of each player in the SNAPSHOT is the item it holds (`0xFF`: none), to show it on the HUD or in its hand.

## Bombs (held and thrown items)

A `bomb` item is not applied on pickup: the player **holds** it (one at a time; if he already holds one, the new item stays on the ground). **ATTACK throws it** instead of the melee attack, in the direction he faces. The bomb flies with gravity, bounces off the stage and platforms, and explodes **on contact with a player** or when the fuse ends. Its thrower does not trigger it during the first 0.3 s.

Extra fields for `"effect": "bomb"` (all optional, an error on any other effect): `throw_speed` (500 px/s), `radius` (120 px), `damage` (20 %), `knockback` (600 px/s), `knockback_scale` (10 px/s per %), `bounce` (0.5, share of speed kept per bounce, 0 to 1), `fuse` (4 s).

The game layer never touches server state: an explosion adds one `explosion_hit` per player in the radius to a log, and the server applies it with its own `hitPlayer`.

## Notes

- `input_system` has a new last parameter (`sparse_array<component::boost> const &`): only `register_physics_systems` calls it.
- Players do not need a `boost` component: it is created on the first speed or jump pickup.
