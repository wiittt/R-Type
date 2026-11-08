# Blast Grid protocol

The messages between the Blast Grid client and server. It follows the same design as the [Smash protocol](../Protocol/Protocol.md): same transport, same header, same lobby. Only the game messages differ.

Code: [Protocol.hpp](../../game2/include/blastgrid/Protocol.hpp), [Protocol.cpp](../../game2/src/protocol/Protocol.cpp)

## Transport and format

- UDP over IPv4, port `4243` by default. One datagram is one message.
- Every datagram is a 2-byte **sequence number**, then a 1-byte **opcode**, then its payload. The engine adds and removes the sequence number (see [Sequence numbers](../Protocol/Protocol.md#sequence-numbers)).
- Numbers are little-endian, floats are 32-bit IEEE 754, fields have no padding.
- A datagram is 3 to 1400 bytes.
- The grid is made of square tiles of 48 px (`TILE_SIZE`). Column 0, row 0 is the top-left tile. Positions are in pixels: the tile at column `c`, row `r` starts at `(48 × c, 48 × r)`.

Sizes and offsets below are for the message: add the 2 bytes of the sequence number in front to get the datagram.

## Opcodes

| Opcode | Name | Direction | Size (bytes) | Payload |
| --- | --- | --- | --- | --- |
| `0x01` | CONNECT_REQUEST | client → server | 1 | none |
| `0x02` | CONNECT_ACCEPT | server → client | 2 | `slot` u8 |
| `0x03` | DISCONNECT | client → server | 1 | none |
| `0x04` | CONNECT_REJECT | server → client | 1 | none |
| `0x05` | PLAYER_LEFT | server → client | 2 | `slot` u8 |
| `0x10` | PLAYER_READY | client → server | 1 | none |
| `0x11` | LIST_ROOMS | client → server | 1 | none |
| `0x12` | ROOM_LIST | server → client | 2 + 3 × rooms | see [Room list](#room-list) |
| `0x13` | CREATE_ROOM | client → server | 1 | none |
| `0x14` | JOIN_ROOM | client → server | 2 | `roomId` u8 |
| `0x15` | LEAVE_ROOM | client → server | 1 | none |
| `0x20` | PLAYER_INPUT | client → server | 2 | `buttons` u8 |
| `0x30` | SNAPSHOT | server → client | 10 + 6 × players + width × height + 16 × entities | see [Snapshot](#snapshot) |

## Session

The lobby works exactly as in Smash (see [Session](../Protocol/Protocol.md#5-session)):

1. The client sends CONNECT_REQUEST every 0.5 s until a ROOM_LIST arrives. It sends LIST_ROOMS every 1 to 2 s to refresh it and stay known.
2. It sends CREATE_ROOM or JOIN_ROOM every 0.5 s until CONNECT_ACCEPT (with its `slot`, 0 to 3) or CONNECT_REJECT arrives. A room holds 4 players and can only be joined in phase WAITING.
3. When the player is ready, it sends PLAYER_READY. The first round starts when at least 2 players are in the room and all of them are ready.
4. It sends PLAYER_INPUT every frame. The server keeps the newest one and ignores a late or duplicated one, using its sequence number.
5. The server sends a SNAPSHOT to every player of the room 60 times per second.
6. On quit, the client sends DISCONNECT. LEAVE_ROOM goes back to the lobby. In both cases, the other players receive PLAYER_LEFT.

A client the server receives nothing from for 5 s is forgotten. PLAYER_INPUT, sent every frame, keeps a player known.

## Buttons

`buttons` in PLAYER_INPUT. A bit is 1 while the button is held down. Bits 5 to 7 MUST be 0.

| Bit | Value | Button |
| --- | --- | --- |
| 0 | `0x01` | LEFT |
| 1 | `0x02` | RIGHT |
| 2 | `0x04` | UP |
| 3 | `0x08` | DOWN |
| 4 | `0x10` | BOMB |

- A player standing on a tile starts moving to the next tile when a direction is held. If several are held, UP wins over DOWN, then LEFT, then RIGHT. Once started, a move always ends on the next tile.
- BOMB drops a bomb when the bit goes from 0 to 1. Holding it does not drop more bombs.

Example: UP and BOMB held gives `20 14`.

## Snapshot

The whole state of the room, including the grid. The client draws what is in the newest SNAPSHOT: an entity that appears is new, an entity that is missing was removed.

| Offset | Field | Type | |
| --- | --- | --- | --- |
| 0 | opcode | u8 | `0x30` |
| 1 | `phase` | u8 | See [Phase](#phase) |
| 2 | `round` | u8 | Number of the round, starting at 1. 0 in WAITING |
| 3 | `winner` | u8 | Slot of the round winner in ROUND_OVER, of the match winner in MATCH_OVER. `0xFF` otherwise, or for a draw |
| 4 | `timeLeft` | u16 | Seconds left, rounded up, in COUNTDOWN, ROUND_OVER and MATCH_OVER. `0xFFFF` otherwise |
| 6 | `width` | u8 | Columns of the grid, 5 to 31 |
| 7 | `height` | u8 | Rows of the grid, 5 to 17 |
| 8 | `playerCount` | u8 | 0 to 4 |
| 9 | players | 6 bytes × `playerCount` | See below |
| 9 + 6 × `playerCount` | tiles | `width` × `height` bytes | One byte per tile, row by row from the top-left one. See [Tile](#tile) |
| after the tiles | `entityCount` | u8 | 0 to 32 |
| then | entities | 16 bytes × `entityCount` | See below |

Player, for the HUD:

| Offset | Field | Type | |
| --- | --- | --- | --- |
| +0 | `slot` | u8 | 0 to 3 |
| +1 | `alive` | u8 | 1 while in the round, 0 once caught by a flame |
| +2 | `wins` | u8 | Rounds won in this match |
| +3 | `bombs` | u8 | Bombs it can have at the same time |
| +4 | `range` | u8 | Fire range, in tiles |
| +5 | `speed` | u8 | Tiles per second |

Entity:

| Offset | Field | Type | |
| --- | --- | --- | --- |
| +0 | `id` | u32 | Unique while the entity exists. May be reused after it is removed |
| +4 | `type` | u8 | 0 PLAYER, 1 BOMB |
| +5 | `slot` | u8 | The player for a PLAYER, the player who dropped it for a BOMB |
| +6 | `state` | u8 | See [Entity state](#entity-state) |
| +7 | `facing` | u8 | 0 DOWN, 1 UP, 2 LEFT, 3 RIGHT |
| +8 | `x` | f32 | Left side, in pixels |
| +12 | `y` | f32 | Top side, in pixels |

A bomb is always on a tile (`x` and `y` are multiples of 48). A walking player is between two tiles. A player out of the round is still in the players list, but not in the entities.

Example: a 2-player snapshot on a 7x5 grid with 2 entities is 10 + 12 + 35 + 32 = 89 bytes, 91 with the sequence number. The full 15x13 arena with 4 players and 28 entities is 677 bytes.

### Tile

| Bits | Meaning |
| --- | --- |
| 0 to 3 (`& 0x0F`) | 0 FLOOR, 1 WALL, 2 CRATE, 3 BOMB_UP, 4 FIRE_UP, 5 SPEED_UP (a power-up lying on the floor) |
| 7 (`& 0x80`) | The tile is burning. A player on it is out |

Example: `0x80` is burning floor, `0x03` is a bomb-up power-up.

### Phase

| Value | Name | |
| --- | --- | --- |
| 0 | WAITING | Players join, walk around and send PLAYER_READY |
| 1 | COUNTDOWN | The round is about to start. Nothing moves |
| 2 | PLAYING | |
| 3 | ROUND_OVER | Nothing moves. The next round or MATCH_OVER comes after the timer |
| 4 | MATCH_OVER | Back to WAITING after the timer |

### Entity state

| Value | Name | |
| --- | --- | --- |
| 0 | IDLE | A player standing on a tile, or a bomb |
| 1 | WALK | A player moving to the next tile |
| 2 | BLINK | A bomb in its last 0.8 s: the client should make it flash |

## Room list

The answer to CONNECT_REQUEST, LIST_ROOMS and LEAVE_ROOM, as in Smash.

| Offset | Field | Type | |
| --- | --- | --- | --- |
| 0 | opcode | u8 | `0x12` |
| 1 | `roomCount` | u8 | 0 to 8 |
| 2 | rooms | 3 bytes × `roomCount` | `id` u8, `players` u8, `phase` u8 ([Phase](#phase)) |

## Errors and robustness

- A datagram shorter than 3 bytes or bigger than 1400 bytes is dropped.
- A message too short for its opcode, or with an unknown opcode, is ignored. A SNAPSHOT announcing a grid bigger than 31x17 is refused by `readSnapshot`.
- PLAYER_READY and PLAYER_INPUT from a client that is not a player of the room are ignored. PLAYER_READY is only taken into account in WAITING.
- The server keeps 32 client addresses at most (8 rooms × 4 players), lobby included.
