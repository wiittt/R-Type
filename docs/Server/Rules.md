# Match rules

The rules of a match (gravity, lives, how the match ends, arena) are read from a JSON file when the server starts. Every room created afterwards uses them.

Code: [rules.hpp](../../include/game/rules.hpp), [rules.cpp](../../src/game/rules.cpp) (file loading), [HandleMatch.cpp](../../src/server/smash/HandleMatch.cpp) (match flow)

## Starting the server

```sh
./r-type_server                         # port 4242, rules from config/rules.json
./r-type_server 4242 my_rules.json      # another rules file
./r-type_server 4242 my_rules.json my_items.json   # and another items file
./r-type_server --help                  # usage
```

- The port must be a whole number from 1 to 65535: `70000`, `42abc`, `-1` or an empty string are refused. At most three arguments are accepted.
- A wrong argument stops the server with exit code 84 and prints the usage.
- Without a second argument, the server reads `config/rules.json`. If that file does not exist, it uses the default rules.
- Without a third argument, the server reads `config/items.json` (format in [Items](../Engine/Items.md)). If that file does not exist, the fights have no items.
- A file given on the command line must exist.
- An invalid file stops the server with exit code 84 and an error that names the wrong key.

## File format

```json
{
    "gravity": 2000,
    "lives": 3,
    "mode": "lives",
    "time_limit": 180,
    "arena": "classic"
}
```

| Field | Type | Default | Allowed values | Used in |
| --- | --- | --- | --- | --- |
| `gravity` | number (px/s², downward) | 2000 | 0 to 20000 | both modes |
| `lives` | integer | 3 | 1 to 99 | `lives` mode |
| `mode` | string | `"lives"` | `"lives"` or `"timer"` | |
| `time_limit` | number (s) | 180 | 1 to 3600 | `timer` mode |
| `arena` | string | `"classic"` | `"classic"` or `"twin"` (see [Arenas](#arenas)) | both modes |

- A missing field keeps its default value.
- An unknown field is an error, so a typo is never ignored silently.
- A field of the other mode is allowed and ignored (for example `time_limit` in `lives` mode), so switching mode only means changing `mode`.

## Arenas

An arena is a solid stage and one-way platforms above it, defined in [arenas.hpp](../../include/game/arenas.hpp). Positions are in px, in the 1280x720 window of the client.

| Name | Stage (x, y, width × height) | One-way platforms |
| --- | --- | --- |
| `classic` | 240, 560, 800 × 60 | one in the middle: 490, 410, 300 × 20 |
| `twin` | 290, 560, 700 × 60 | two, one on each side: 340, 400 and 720, 400, both 220 × 20 |

What depends on the arena: the platforms sent in the SNAPSHOT, the spawn points (the stage is split in 4 columns, one per slot, and characters drop from y = 300), and where rocks and items fall (anywhere above the stage). The knock-out box is the same for every arena.

The client needs nothing: it draws the PLATFORM entities of the SNAPSHOT.

To add an arena, add its platforms and a line to `ARENAS` in `arenas.hpp`: the rules file accepts its name at once. Keep the top of each platform less than 200 px above the top of the stage: a jump goes about 200 px high with the default gravity.

## Modes

| | `lives` | `timer` |
| --- | --- | --- |
| A player is knocked out (see [Knock-outs](#knock-outs)) | Loses a life. At 0 lives they are out until the next match | Respawns. Their score goes down by 1, and the last player who hit them gets +1 |
| The match ends | When one player or none is left in the arena | When the time is up |
| Winner | The last player in the arena. Nobody left (the last two fell during the same tick) is a draw | The best score (KOs - falls). A tie is a draw |
| HUD | One square per life | The time left. Lives are sent as 0, so no squares |

In both modes, if every other player leaves during the match, the player who stays wins.

## Knock-outs

A player is knocked out when the center of their character leaves the arena: the box from (-300, -600) to (1580, 1040), `ARENA_MIN` / `ARENA_MAX` in [SmashServer.hpp](../../include/server/smash/SmashServer.hpp). The bottom is a fall off the stage. The sides and the top are reached when a hit sends a damaged player flying.

The detection and the respawn are done by the ECS, not by the server:

| Who | What |
| --- | --- |
| `ko_system` ([game_systems.cpp](../../src/game/game_systems.cpp)) | Runs with the physics systems. A character (`lives` + `spawn_point`) out of the `arena_bounds` entity loses a life. With lives left, it goes back to its `spawn_point` with no speed, no damage and state IDLE. At 0, it gets the `eliminated` marker |
| The server ([HandleWorld.cpp](../../src/server/smash/HandleWorld.cpp), `onKnockOut` in [HandleMatch.cpp](../../src/server/smash/HandleMatch.cpp)) | Notices the KO (a life went away during the step) and applies the match rules, which `ko_system` does not know |

What the server does after a KO:

- `lives` mode, during FIGHTING: the life stays lost. An `eliminated` character is taken out of the arena (no body, no speed) until the next match.
- `timer` mode, during FIGHTING: one fall more for the player, one KO for the last player who hit them, and the life is given back. Characters have 1 life in this mode, only so `ko_system` has one to take. The SNAPSHOT still sends 0.
- Outside FIGHTING (WAITING, MATCH_OVER): the fall is free, the life is given back.
- In every case, an attack in progress is cancelled and the last hitter is forgotten.

## Charged attack

The melee attack starts when ATTACK is released, not when it is pressed ([HandleAttack.cpp](../../src/server/smash/HandleAttack.cpp), [HandleWorld.cpp](../../src/server/smash/HandleWorld.cpp)):

- Pressing ATTACK from IDLE starts a charge. While it charges, the character does not run, jump or turn around. The SNAPSHOT still sends IDLE (or RUN while it slows down).
- Released before 0.5 s (`CHARGE_TIME`): the normal attack, 8 % (`ATTACK_DAMAGE`), state ATTACK for 0.25 s.
- Released after 0.5 s: the charged attack, twice the damage (`CHARGED_DAMAGE_SCALE`, so 16 %), same hitbox. The SNAPSHOT sends the state SPECIAL for 0.4 s (`CHARGED_ATTACK_DURATION`), so the client plays the special animation. The knockback is stronger because it grows with the damage of the target.
- Held 1.5 s (`CHARGE_MAX`): the charged attack goes off by itself. Holding the button longer does nothing until it is pressed again.
- Being hit, starting a shield, a KO or the end of the fight cancels the charge: nothing goes off.
- Holding a bomb, ATTACK still throws it at once, with no charge.

## Shield

Holding SHIELD on the ground puts the character in the SHIELD state ([HandleShield.cpp](../../src/server/smash/HandleShield.cpp)):

- It cannot move: no running, no jump, no drop through the one-way platform, and it does not turn around.
- It cannot attack: ATTACK and SPECIAL are ignored. Pressed at the same time as SHIELD, the shield wins.
- Every hit is blocked (melee attack, projectile or rock): no damage, no knockback, no hitstun, and the last hitter does not change. The projectile or the rock still breaks on it.
- It only starts from IDLE on the ground: not in the air, not during an attack or a hitstun. It ends as soon as the button is released.
- The SNAPSHOT sends the state SHIELD. There is no time limit.

## Hitstop

When a hit lands, the whole room freezes for a moment, so the hit is felt ([registry::freeze](../Engine/Physics.md#hitstop-freeze)). Nothing moves, falls or counts down. The client needs no code: it receives the same positions while the freeze lasts.

| Event | Freeze | Where |
| --- | --- | --- |
| A hit (melee, rock, bomb) | 0.03 s + 0.004 s per % of the hit, 0.12 s at most: about 0.06 s for an attack, about 0.09 s for a charged attack, 0.07 s for a rock | `hitPlayer` in [HandleAttack.cpp](../../src/server/smash/HandleAttack.cpp) |
| A KO during FIGHTING | 0.15 s (`KO_HITSTOP`) | `onKnockOut` in [HandleMatch.cpp](../../src/server/smash/HandleMatch.cpp) |
| The last life of a player (`lives` mode) | 0.3 s (`LAST_KO_HITSTOP`) | same |

- A projectile (special attack) does not freeze the game, nor does a hit blocked by a shield.
- The server timers (attack, hitstun, charge, rocks, items, match timer) use `registry::dt()`, which is 0 during the freeze: they wait too. The inputs are still read, so a button pressed during the freeze is not lost.
- The values are in [SmashServer.hpp](../../include/server/smash/SmashServer.hpp) (`HITSTOP_*`).

## Match flow

```
WAITING ──► COUNTDOWN ──► FIGHTING ──► MATCH_OVER ──► WAITING
```

| Phase | What happens | Ends when |
| --- | --- | --- |
| WAITING | Players can join and move around. Falls cost nothing | At least 2 players are in the room and all of them sent PLAYER_READY |
| COUNTDOWN | Everybody is put back on their spawn point with full lives and no damage. Inputs are ignored | After 3 s. If a player leaves and fewer than 2 are left, the room goes back to WAITING |
| FIGHTING | The rules above apply. A rock falls on the stage every 4 s (see [Falling rocks](#falling-rocks)) | See [Modes](#modes) |
| MATCH_OVER | `winner` is in the SNAPSHOT. Inputs are ignored | After 5 s. Every player must send PLAYER_READY again |

Nobody can join a room once it left WAITING. The SNAPSHOT field `timeLeft` holds the seconds left in COUNTDOWN, and in FIGHTING in `timer` mode (see [Protocol](../Protocol/Protocol.md#snapshot-0x30)).

### Falling rocks

The arena event of the match, in [HandleRocks.cpp](../../src/server/smash/HandleRocks.cpp). Every `ROCK_INTERVAL` (4 s) of FIGHTING, a rock appears just above the screen at a random x over the stage, and falls slowly enough to be dodged (gravity × `ROCK_GRAVITY_SCALE`, about 1.1 s to reach the stage). It hits every player it touches (+`ROCK_DAMAGE` %, knockback away from the rock), then breaks on the first thing it touches. A rock hit gives the KO to nobody, and replaces the last player who hit the victim. The rocks still falling are removed when the match ends.

In the ECS, a rock is a `hit_box` with a `velocity` and a `gravity_scale` but no `owner`: projectiles have an owner and no gravity, characters have no hit_box. So the engine's gravity, movement, hit report and lifetime systems handle it with no new component.

The countdown and results durations, and the minimum number of players, are constants in [SmashServer.hpp](../../include/server/smash/SmashServer.hpp) (`COUNTDOWN_TIME`, `RESULTS_TIME`, `MIN_PLAYERS`).

## Adding a rule

1. Add the field and its default value to `game_rules` in `rules.hpp`.
2. Add its key to `KEYS` in `rules.cpp` and read it with its checks in `parse_rules`.
3. Use it in the server (`_rules` in `SmashServer`).
4. Add a row to the table above, and the field to `config/rules.json`.
