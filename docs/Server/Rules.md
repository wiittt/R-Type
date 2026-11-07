# Match rules

The rules of a match (gravity, lives, how the match ends) are read from a JSON file when the server starts. Every room created afterwards uses them.

Code: [rules.hpp](../../include/game/rules.hpp), [rules.cpp](../../src/game/rules.cpp) (file loading), [HandleMatch.cpp](../../src/server/smash/HandleMatch.cpp) (match flow)

## Starting the server

```sh
./r-type_server                         # port 4242, rules from config/rules.json
./r-type_server 4242 my_rules.json      # another rules file
```

- Without a second argument, the server reads `config/rules.json`. If that file does not exist, it uses the default rules.
- A file given on the command line must exist.
- An invalid file stops the server with exit code 84 and an error that names the wrong key.

## File format

```json
{
    "gravity": 2000,
    "lives": 3,
    "mode": "lives",
    "time_limit": 180
}
```

| Field | Type | Default | Allowed values | Used in |
| --- | --- | --- | --- | --- |
| `gravity` | number (px/s², downward) | 2000 | 0 to 20000 | both modes |
| `lives` | integer | 3 | 1 to 99 | `lives` mode |
| `mode` | string | `"lives"` | `"lives"` or `"timer"` | |
| `time_limit` | number (s) | 180 | 1 to 3600 | `timer` mode |

- A missing field keeps its default value.
- An unknown field is an error, so a typo is never ignored silently.
- A field of the other mode is allowed and ignored (for example `time_limit` in `lives` mode), so switching mode only means changing `mode`.

## Modes

| | `lives` | `timer` |
| --- | --- | --- |
| A player falls off the stage | Loses a life. At 0 lives they are out until the next match | Respawns. Their score goes down by 1, and the last player who hit them gets +1 |
| The match ends | When one player or none is left in the arena | When the time is up |
| Winner | The last player in the arena. Nobody left (the last two fell during the same tick) is a draw | The best score (KOs - falls). A tie is a draw |
| HUD | One square per life | The time left. Lives are sent as 0, so no squares |

In both modes, if every other player leaves during the match, the player who stays wins.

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
