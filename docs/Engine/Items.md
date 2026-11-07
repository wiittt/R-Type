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

## Server integration (3 lines)

```cpp
// main: after rules
items_config items = items_loader::load_items("config/items.json");   // pass it to the room like the rules

// SmashServer constructor
_items(items, item_area{STAGE_POS.x, STAGE_POS.x + STAGE_SIZE.x, -100.F}, std::random_device{}())

// game loop, next to the rocks
if (_phase == smashPacket::MatchPhase::FIGHTING) _items.update(_registry, dt);
// when a fight ends / players are reset (where removeProjectiles is called)
item_spawner::clear(_registry);
```

Snapshot: add `ITEM` at the END of `EntityType`, and in `sendSnapshot`:

```cpp
for (auto &&[id, pos, col, thing] : indexed_zipper(positions, colliders, world.get_components<component::item>())) {
    auto info = makeEntityInfo(id, smashPacket::EntityType::ITEM, pos.p + col.offset, col.size);
    info.slot = thing.kind;   // for an ITEM, `slot` is the index of the definition in items.json
    snapshot.entities.push_back(info);
}
```

## Client

Load the same `items.json`. For an `ITEM` entity, `items[entity.slot]` gives the texture name; `asset_table::id_of(name)` gives the texture id (placeholder if unknown). Draw a plain rectangle if `texture` is empty.

## Bombs (held and thrown items)

A `bomb` item is not applied on pickup: the player **holds** it (one at a time; if he already holds one, the new item stays on the ground). **ATTACK throws it** instead of the melee attack, in the direction he faces. The bomb flies with gravity, bounces off the stage and platforms, and explodes **on contact with a player** or when the fuse ends. Its thrower does not trigger it during the first 0.3 s.

Extra fields for `"effect": "bomb"` (all optional, an error on any other effect): `throw_speed` (500 px/s), `radius` (120 px), `damage` (20 %), `knockback` (600 px/s), `knockback_scale` (10 px/s per %), `bounce` (0.5, share of speed kept per bounce, 0 to 1), `fuse` (4 s).

The game layer never touches server state: an explosion adds one `explosion_hit` per player in the radius to a log, and the server applies it with its own `hitPlayer`.

```cpp
// applyInputs: ATTACK pressed while idle
if (!throw_held_item(_registry, player.entity, player.facingLeft, _items.config()))
    startAttack(player);                       // not holding a bomb: normal attack

// updateCombat (after run_systems), next to updateProjectiles
for (auto const &hit : take_explosions(_registry))
    for (auto &entry : _players)
        if (entry.second.entity == hit.victim)
            hitPlayer(entry.second, hit.box, hit.toward_left, slotOf(hit.owner));
```

Snapshot: add `BOMB` at the END of `EntityType`, and send every entity that has a `component::bomb` (position + collider, like `ITEM`; `slot` = `slotOf(owner)`). The client draws it as an item (rectangle if no texture). The held item is not shown in the HUD yet (it would need a field in `PlayerInfo`).

`item_spawner::clear` also removes bombs and held items: call it at the end of a fight.

## Notes

- `input_system` has a new last parameter (`sparse_array<component::boost> const &`): only `register_physics_systems` calls it.
- Players do not need a `boost` component: it is created on the first speed or jump pickup.
