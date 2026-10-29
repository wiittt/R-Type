# Protocol

The client and the server talk over UDP with a binary protocol. One datagram is one message.

Each message is a 1-byte **opcode** followed by its data. Numbers are little-endian and floats are 32-bit (IEEE 754). Positions are in pixels, Y goes down, and `(x, y)` is the top-left corner of the entity.

Code: [include/protocol/Protocol.hpp](../include/protocol/Protocol.hpp)

## Opcodes

| Opcode | Name | Direction | Data |
|---|---|---|---|
| `0x01` | CONNECT_REQUEST | client → server | none |
| `0x02` | CONNECT_ACCEPT | server → client | `slot` u8 |
| `0x03` | DISCONNECT | client → server | none |
| `0x04` | CONNECT_REJECT | server → client | none |
| `0x05` | PLAYER_LEFT | server → client | `slot` u8 |
| `0x10` | PLAYER_READY | client → server | none |
| `0x11` | LIST_ROOMS | client → server | none |
| `0x12` | ROOM_LIST | server → client | see [Room list](#room-list) |
| `0x13` | CREATE_ROOM | client → server | none |
| `0x14` | JOIN_ROOM | client → server | `roomId` u8 |
| `0x15` | LEAVE_ROOM | client → server | none |
| `0x20` | PLAYER_INPUT | client → server | `buttons` u8 |
| `0x30` | SNAPSHOT | server → client | see [Snapshot](#snapshot) |
| `0x40` | PLAYER_DIED | server → client | see [Player died](#player-died) |

## How a game goes

1. The client sends CONNECT_REQUEST until it gets a ROOM_LIST: it is now in the lobby. It can send LIST_ROOMS to refresh the list.
2. The client sends CREATE_ROOM or JOIN_ROOM until it gets an answer:
   - CONNECT_ACCEPT gives the player its `slot` (0 to 3) in the room, used for its color and its place on the HUD.
   - CONNECT_REJECT means the room does not exist, is full (4 players), its match has already started, or the server already has 8 rooms.

   Sending CREATE_ROOM or JOIN_ROOM again while already in a room only gets CONNECT_ACCEPT again, so retrying is safe. To change room, send LEAVE_ROOM first (the server answers with a ROOM_LIST), or JOIN_ROOM another room directly.
3. In the room, the player presses a key to send PLAYER_READY. The match starts when at least 2 players are connected and all of them are ready.
4. During the game, the client sends PLAYER_INPUT every frame with the buttons currently held.
5. The server sends a SNAPSHOT of its room to every client in it, 60 times per second.
6. When a player is knocked out of the arena, every client of the room receives PLAYER_DIED.
7. A client that quits sends DISCONNECT. If the server receives nothing from a player for 3 seconds, it considers that the client crashed. In both cases, the other clients of the room receive PLAYER_LEFT. LEAVE_ROOM also sends PLAYER_LEFT, but the client stays in the lobby.

A client in the lobby must send LIST_ROOMS at least every 5 seconds, otherwise the server forgets it. A room is closed as soon as nobody is in it.

The server ignores packets that are too short or have an unknown opcode.

## Buttons

`buttons` in PLAYER_INPUT has one bit per button held down:

| Bit | Value | Button |
|---|---|---|
| 0 | `0x01` | LEFT |
| 1 | `0x02` | RIGHT |
| 2 | `0x04` | JUMP |
| 3 | `0x08` | ATTACK (melee) |
| 4 | `0x10` | SPECIAL (ranged) |
| 5 | `0x20` | SHIELD |

Example: RIGHT and JUMP held gives the packet `20 06`.

## Snapshot

The whole state of the game. The client draws what is in it: an entity that appears is new, an entity that is missing was destroyed.

| Field | Type | |
|---|---|---|
| `phase` | u8 | 0 WAITING, 1 COUNTDOWN, 2 FIGHTING, 3 ROUND_OVER, 4 MATCH_OVER |
| `round` | u8 | Current round, starting at 1 |
| `winner` | u8 | Slot of the round or match winner, `0xFF` if none |
| `playerCount` | u8 | |
| players | 5 bytes each | See below |
| `entityCount` | u8 | 64 max |
| entities | 20 bytes each | See below |

Player:

| Field | Type | |
|---|---|---|
| `slot` | u8 | 0 to 3 |
| `lives` | u8 | Lives left in this round |
| `damage` | u16 | Damage % |
| `wins` | u8 | Rounds won |

Entity:

| Field | Type | |
|---|---|---|
| `id` | u32 | |
| `type` | u8 | 0 PLAYER, 1 PLATFORM, 2 PROJECTILE, 3 ROCK |
| `slot` | u8 | Slot of the player it is or belongs to, `0xFF` if none |
| `state` | u8 | 0 IDLE, 1 RUN, 2 JUMP, 3 ATTACK, 4 SPECIAL, 5 HIT, 6 SHIELD |
| `facingLeft` | u8 | 1 if facing left |
| `x`, `y` | f32 | Position |
| `width`, `height` | u16 | Size in pixels |

A client's own character is the PLAYER entity with its slot.

## Room list

The rooms that exist, answer to CONNECT_REQUEST, LIST_ROOMS and LEAVE_ROOM.

| Field | Type | |
|---|---|---|
| `roomCount` | u8 | 8 max |
| rooms | 3 bytes each | See below |

Room:

| Field | Type | |
|---|---|---|
| `id` | u8 | Id to send in JOIN_ROOM |
| `players` | u8 | 0 to 4 |
| `phase` | u8 | Same values as `phase` in [Snapshot](#snapshot). Only a WAITING room can be joined |

Example: room 0 with 2 players waiting and room 1 with 4 players fighting gives `12 02 00 02 00 01 04 02`.

## Player died

Sent to every client when a player leaves the arena (ring-out). The client can use it for a KO effect and sound.

| Field | Type | |
|---|---|---|
| `slot` | u8 | Slot of the player who died |
| `killer` | u8 | Slot of the last player who hit them, `0xFF` if none (self-destruct) |
| `livesLeft` | u8 | Lives left in this round, 0 means the player is out until the next round |

Example: player 2 (slot 1) knocked out by player 1 (slot 0) with 2 lives left gives `40 01 00 02`.

This is a one-off event. If it is lost, the next SNAPSHOT still carries the correct `lives`, so the client must not rely on PLAYER_DIED to update the HUD.
