# Protocol

This document describes every message exchanged between the client and the server. It is meant to be enough to write a new client without reading the server code.

Code: [Protocol.hpp](../../include/protocol/Protocol.hpp), [Protocol.cpp](../../src/protocol/Protocol.cpp), [Packet.hpp](../../include/engine/network/Packet.hpp)

The words **MUST**, **SHOULD** and **MAY** are used as in [RFC 2119](https://www.rfc-editor.org/rfc/rfc2119): MUST is required, SHOULD is strongly recommended, MAY is optional.

## Contents

1. [Overview](#1-overview)
2. [Data types and encoding](#2-data-types-and-encoding)
3. [Message format](#3-message-format)
4. [Opcodes](#4-opcodes)
5. [Session](#5-session)
6. [Messages](#6-messages)
7. [Enumerations](#7-enumerations)
8. [Timing and reliability](#8-timing-and-reliability)
9. [Errors and robustness](#9-errors-and-robustness)
10. [Writing a client](#10-writing-a-client)
11. [Implementation status](#11-implementation-status)

## 1. Overview

- **Transport:** UDP over IPv4. The server listens on port `4242` by default (`./r-type_server [port]`).
- **One datagram is one message.** A message is never split over several datagrams and a datagram never holds two messages.
- **Binary:** every field is written as raw bytes, never as text.
- **The server is authoritative.** The client only sends what the player presses. The server runs the game and sends back the state. The client draws what it receives and never decides anything about the game.
- **Rooms:** the server runs several games at once, called rooms. A client first arrives in the **lobby**, then creates or joins a room. Each room holds up to 4 players and has its own match.

Terms used below:

| Term | Meaning |
|---|---|
| client | One running game client, identified by the server with its address (IP + port) |
| lobby | Where a connected client is when it is not in a room |
| room | One game instance: one arena, up to 4 players, one match |
| slot | Place of a player in its room, 0 to 3. Gives its color and its place on the HUD |
| tick | One step of the server game loop. There are 60 ticks per second |

## 2. Data types and encoding

| Type | Size | Encoding |
|---|---|---|
| `u8` | 1 byte | Unsigned integer |
| `u16` | 2 bytes | Unsigned integer, little-endian |
| `u32` | 4 bytes | Unsigned integer, little-endian |
| `f32` | 4 bytes | IEEE 754 single-precision float, little-endian |

- Fields are written one after the other, in the order of the tables below, **with no padding** between them.
- Enumerations (opcodes, phases, states...) are sent as `u8`.
- Booleans are sent as `u8`: `0` is false, `1` is true.
- Positions and sizes are in pixels. The arena is drawn in a 1280x720 window. X goes right, **Y goes down**, and `(x, y)` is the **top-left corner** of an entity.

The current implementation copies the values as they are in memory. This gives little-endian on every supported platform (x86-64 Linux and Windows), so Linux and Windows clients can play together.

## 3. Message format

Every datagram is a 2-byte **sequence number** followed by one **message**:

```
+----------+--------+---------------------------+
| sequence | opcode | payload (0 to 1397 bytes) |
|   u16    |   u8   |  depends on the opcode    |
+----------+--------+---------------------------+
           |<------------- message ------------>|
```

- The **sequence number** says in which order the sender sent its datagrams. See [Sequence numbers](#sequence-numbers).
- The **opcode** says what the message is and how to read the rest.
- The **payload** follows. Its layout is given for each message in [Messages](#6-messages). Many messages have no payload.
- A datagram MUST be **3 to 1400 bytes**. 1400 stays under the usual 1500-byte MTU, so a datagram is never split by IP. The largest message (a full SNAPSHOT) is 1316 bytes, so 1318 bytes with its sequence number.

Sizes, offsets and examples in the rest of this document are for the **message**: add the 2 bytes of the sequence number in front to get the datagram. Example: PLAYER_INPUT with RIGHT and JUMP held, as the 8th datagram of a client (number 7), is `07 00 20 06`.

### Sequence numbers

- Each sender keeps its own counter: the client has one for the server, and the server has one per client. The counter starts at 0 and adds 1 for **every datagram**, whatever its message.
- After 65535 it goes back to 0. To compare two numbers `a` and `b`, compute `distance = (a - b) modulo 65536`: `a` is newer if `distance` is between 1 and 32767. Equal numbers mean the datagram is a duplicate.
- A counter is not reset when a client changes room. It only starts again from 0 if the server forgets the client (DISCONNECT or timeout) or the client opens a new socket.
- Numbers are not unique for a whole session, and a receiver MUST NOT assume they have no gaps: a gap means a datagram was lost or has not arrived yet.

What each side does with them:

| Receiver | Message | Rule |
|---|---|---|
| Server | PLAYER_INPUT | Ignored if not newer than the last input it accepted from this player in this room. The first input in a room is always accepted |
| Client | SNAPSHOT | SHOULD be ignored if not newer than the last SNAPSHOT it accepted, otherwise a late datagram puts the game back in the past. The client MUST forget its last number when it receives CONNECT_ACCEPT, because the server's counter may have started again from 0 |

Other messages are handled whatever their number: each one is safe to receive twice, and dropping a late one would lose it.

## 4. Opcodes

Opcodes are grouped by range:

| Range | Group |
|---|---|
| `0x00` to `0x0F` | Connection |
| `0x10` to `0x1F` | Lobby and rooms |
| `0x20` to `0x2F` | Player inputs |
| `0x30` to `0x3F` | World synchronization |
| `0x40` to `0x4F` | Game events |

| Opcode | Name | Direction | Message size (bytes) | Payload |
|---|---|---|---|---|
| `0x01` | [CONNECT_REQUEST](#connect_request-0x01) | client → server | 1 | none |
| `0x02` | [CONNECT_ACCEPT](#connect_accept-0x02) | server → client | 2 | `slot` u8 |
| `0x03` | [DISCONNECT](#disconnect-0x03) | client → server | 1 | none |
| `0x04` | [CONNECT_REJECT](#connect_reject-0x04) | server → client | 1 | none |
| `0x05` | [PLAYER_LEFT](#player_left-0x05) | server → client | 2 | `slot` u8 |
| `0x10` | [PLAYER_READY](#player_ready-0x10) | client → server | 1 or 2 | `skin` u8 (optional) |
| `0x11` | [LIST_ROOMS](#list_rooms-0x11) | client → server | 1 | none |
| `0x12` | [ROOM_LIST](#room_list-0x12) | server → client | 2 + 3 × rooms | room list |
| `0x13` | [CREATE_ROOM](#create_room-0x13) | client → server | 1 | none |
| `0x14` | [JOIN_ROOM](#join_room-0x14) | client → server | 2 | `roomId` u8 |
| `0x15` | [LEAVE_ROOM](#leave_room-0x15) | client → server | 1 | none |
| `0x20` | [PLAYER_INPUT](#player_input-0x20) | client → server | 2 | `buttons` u8 |
| `0x30` | [SNAPSHOT](#snapshot-0x30) | server → client | 8 + 7 × players + 20 × entities | game state |
| `0x40` | [PLAYER_DIED](#player_died-0x40) | server → client | 4 | `slot`, `killer`, `livesLeft` |

## 5. Session

### Client states

From the server's point of view, a client is always in one of these states:

```
                 CONNECT_REQUEST
   (unknown) ─────────────────────►  LOBBY  ◄──────────────────┐
       ▲                              │  ▲                     │
       │            CREATE_ROOM /     │  │ LEAVE_ROOM          │
       │            JOIN_ROOM         │  │                     │
       │            (CONNECT_ACCEPT)  ▼  │                     │
       │                             IN ROOM ──── JOIN_ROOM ───┘
       │                              │          another room
       │   DISCONNECT or timeout      │          (switches room)
       └──────────────────────────────┘
```

- **unknown → LOBBY:** any datagram makes the client known. A client SHOULD start with CONNECT_REQUEST, which is answered with a ROOM_LIST.
- **LOBBY → IN ROOM:** CREATE_ROOM or JOIN_ROOM, answered with CONNECT_ACCEPT. On CONNECT_REJECT the client stays in the lobby.
- **IN ROOM → LOBBY:** LEAVE_ROOM. The other players of the room receive PLAYER_LEFT.
- **any → unknown:** DISCONNECT, or no datagram for too long (see [Timeouts](#timeouts)).

### A typical game

```
Client A                         Server                         Client B
   │ CONNECT_REQUEST (every 0.5 s)  │                               │
   │──────────────────────────────►│                               │
   │◄──────────────────────────────│ ROOM_LIST (0 rooms)           │
   │ CREATE_ROOM                    │                               │
   │──────────────────────────────►│ creates room 0                │
   │◄──────────────────────────────│ CONNECT_ACCEPT slot 0         │
   │                                │               CONNECT_REQUEST │
   │                                │◄──────────────────────────────│
   │                                │ ROOM_LIST (room 0, 1 player)  │
   │                                │──────────────────────────────►│
   │                                │                 JOIN_ROOM 0   │
   │                                │◄──────────────────────────────│
   │                                │ CONNECT_ACCEPT slot 1         │
   │                                │──────────────────────────────►│
   │ PLAYER_READY                   │                  PLAYER_READY │
   │──────────────────────────────►│◄──────────────────────────────│
   │ PLAYER_INPUT (every frame)     │    PLAYER_INPUT (every frame) │
   │──────────────────────────────►│◄──────────────────────────────│
   │◄──────────────────────────────│──────────────────────────────►│
   │         SNAPSHOT (60 per second, to every player of room 0)    │
   │                                │                               │
   │ DISCONNECT                     │                               │
   │──────────────────────────────►│ PLAYER_LEFT slot 0            │
   │                                │──────────────────────────────►│
```

### Match

Inside a room, the match goes through these phases (sent in every SNAPSHOT, values in [Match phase](#match-phase)):

```
WAITING ──► COUNTDOWN ──► FIGHTING ──► ROUND_OVER ──► FIGHTING ... ──► MATCH_OVER ──► WAITING
```

- **WAITING:** players can join. Each player presses a key to send PLAYER_READY. The match starts when at least 2 players are in the room and all of them are ready.
- **COUNTDOWN** (3 s, inputs ignored) then **FIGHTING:** nobody can join the room any more. `timeLeft` in SNAPSHOT gives the seconds left.
- **Falling rocks** (arena event, FIGHTING only): every 4 s, a 50x50 ROCK entity appears just above the screen, at a random x over the stage, and falls. It hits the players it touches (+10 %, knocked away from the rock), then breaks on the first thing it touches: a player or the stage. A rock hit gives nobody the KO. The rocks still falling are removed when the match ends.
- **Items** (FIGHTING only, if the server has an items file): items appear above the stage at random times and fall on it (ITEM entities). A player who touches one picks it up: a heal or a boost acts at once, a bomb is held (`heldItem` in SNAPSHOT) and ATTACK throws it (BOMB entity) instead of hitting. A KO makes the player lose its item and its boosts. Items and bombs are removed when the match ends. See [Items](../Engine/Items.md).
- **ROUND_OVER:** not used yet, a match is one round.
- **MATCH_OVER:** the match has a winner (`winner` in SNAPSHOT, `0xFF` for a draw). After 5 s the room goes back to WAITING, and players MUST send PLAYER_READY again for the next match.

How a match ends (last player with lives, or a time limit) depends on the rules the server was started with: see [Match rules](../Server/Rules.md).

## 6. Messages

Each table gives the byte offset of every field **from the start of the message** (offset 0 is the opcode, right after the [sequence number](#sequence-numbers)). Examples are in hexadecimal and do not show the sequence number.

### Connection

#### CONNECT_REQUEST (0x01)

Client → server. "I am here." First message a client sends.

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x01` |

**Answer:** ROOM_LIST. The client MUST resend CONNECT_REQUEST until it receives a ROOM_LIST (every 0.5 s is recommended).

Sending it again later is harmless: it is answered with a ROOM_LIST and does not take the client out of its room.

Example: `01`

#### CONNECT_ACCEPT (0x02)

Server → client. The client is now a player of the room it asked for.

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x02` |
| 1 | `slot` | u8 | 0 to 3: place of the player in the room |

The client MUST remember its `slot`: its own character is the PLAYER entity with this slot in the SNAPSHOTs.

Example: slot 1 gives `02 01`.

#### DISCONNECT (0x03)

Client → server. The client quits the game.

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x03` |

**Answer:** none. If the client was in a room, the other players receive PLAYER_LEFT. The server forgets the client: to come back, it starts again with CONNECT_REQUEST.

DISCONNECT may be lost like any datagram. The server then removes the client after its timeout.

Example: `03`

#### CONNECT_REJECT (0x04)

Server → client. Answer to CREATE_ROOM or JOIN_ROOM when the client could not enter the room.

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x04` |

Reasons:

- JOIN_ROOM: the room does not exist, it is full (4 players), or its match has already started (phase is not WAITING).
- CREATE_ROOM: the server already runs 8 rooms.

The client stays in the lobby. It MAY send LEAVE_ROOM after a CONNECT_REJECT: it is always safe and makes sure the client is in the lobby.

Example: `04`

#### PLAYER_LEFT (0x05)

Server → client. Another player of the room left (DISCONNECT, LEAVE_ROOM or timeout).

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x05` |
| 1 | `slot` | u8 | Slot of the player who left |

The slot is free again and a new player may take it. The departed player's character is no longer in the next SNAPSHOTs.

Example: the player in slot 2 left gives `05 02`.

### Lobby and rooms

#### PLAYER_READY (0x10)

Client → server. The player is ready to start the match. Only used in a room, in phase WAITING.

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x10` |
| 1 | `skin` | u8 | Optional. Character chosen by the player, 0 to 3 |

- Without `skin`, or with a value over 3, the player keeps the skin it had (0 when it joins).
- The skin only changes in WAITING: once the countdown has started, it is ignored.
- The server sends it to every player in the SNAPSHOT (`skin` of the [Player](#player)), so each client draws the others with their own character.

**Answer:** none. The match starts when every player of the room is ready (see [Match](#match)).

Example: `10 02` (ready, skin 2)

#### LIST_ROOMS (0x11)

Client → server. Asks for the list of rooms.

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x11` |

**Answer:** ROOM_LIST.

A client in the lobby MUST send a datagram at least every 5 seconds, otherwise the server forgets it. Sending LIST_ROOMS every second or two refreshes the list and keeps the client known.

Example: `11`

#### ROOM_LIST (0x12)

Server → client. The rooms that exist. Answer to CONNECT_REQUEST, LIST_ROOMS and LEAVE_ROOM.

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x12` |
| 1 | `roomCount` | u8 | 0 to 8 |
| 2 | rooms | 3 bytes × `roomCount` | See below |

Each room, from offset `2 + 3 × i`:

| Offset in the room | Field | Type | |
|---|---|---|---|
| +0 | `id` | u8 | Id to send in JOIN_ROOM, 0 to 7 |
| +1 | `players` | u8 | Players in the room, 0 to 4 |
| +2 | `phase` | u8 | [Match phase](#match-phase). Only a WAITING room with fewer than 4 players can be joined |

Example: room 0 with 2 players waiting and room 1 with 4 players fighting:

```
12  02  00 02 00  01 04 02
│   │   └ room 0  └ room 1: 4 players, FIGHTING
│   └ 2 rooms
└ ROOM_LIST
```

#### CREATE_ROOM (0x13)

Client → server. Creates a new room and joins it.

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x13` |

**Answer:** CONNECT_ACCEPT (the creator is in slot 0), or CONNECT_REJECT if 8 rooms already exist.

The client MUST resend CREATE_ROOM until it gets an answer. If the client is already in a room, the server does not create a new one: it sends CONNECT_ACCEPT again for the current room, so retrying never creates two rooms. To create another room, send LEAVE_ROOM first.

Example: `13`

#### JOIN_ROOM (0x14)

Client → server. Joins an existing room.

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x14` |
| 1 | `roomId` | u8 | `id` from ROOM_LIST |

**Answer:** CONNECT_ACCEPT with the slot given in the room, or CONNECT_REJECT.

- The client MUST resend JOIN_ROOM until it gets an answer. Asking for the room it is already in only sends CONNECT_ACCEPT again.
- Asking for another room while in a room switches room: the client leaves the first one (its players receive PLAYER_LEFT), then joins the second.

Example: join room 3 gives `14 03`.

#### LEAVE_ROOM (0x15)

Client → server. Leaves the room and goes back to the lobby.

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x15` |

**Answer:** ROOM_LIST. The other players of the room receive PLAYER_LEFT. Sending it from the lobby only returns the ROOM_LIST.

A room is closed as soon as nobody is in it, so its id may be reused by a later room.

Example: `15`

### Player inputs

#### PLAYER_INPUT (0x20)

Client → server. The buttons the player currently holds down.

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x20` |
| 1 | `buttons` | u8 | One bit per button, see [Buttons](#buttons) |

- The client SHOULD send it **every frame** while in a room, even when nothing changed. It is also the heartbeat that tells the server the client is still alive.
- The server keeps the newest value it received and applies it at every tick. A lost PLAYER_INPUT is replaced by the next one. A late or duplicated one is ignored, using its [sequence number](#sequence-numbers).
- Actions that should happen once per press (ATTACK, SPECIAL) are detected by the server when the bit goes from 0 to 1. Holding the button does not repeat the attack.
- ATTACK is charged: the melee attack goes off when the bit goes back to 0, and does twice the damage if the button was held at least 0.5 s. See [Charged attack](../Server/Rules.md#charged-attack).

Example: RIGHT and JUMP held gives `20 06`.

### World synchronization

#### SNAPSHOT (0x30)

Server → client. The **whole state** of the room, sent to every player of the room at every tick (60 per second).

The client draws what is in the newest SNAPSHOT it received, comparing their [sequence numbers](#sequence-numbers):

- An entity whose `id` was not in the previous SNAPSHOT is new.
- An entity that is no longer in the SNAPSHOT was destroyed.

Header:

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x30` |
| 1 | `phase` | u8 | [Match phase](#match-phase) |
| 2 | `round` | u8 | Current round, starting at 1. 0 before the first round |
| 3 | `winner` | u8 | Slot of the round or match winner, `0xFF` if none |
| 4 | `timeLeft` | u16 | Seconds left, rounded up: in COUNTDOWN, and in FIGHTING when the match has a time limit. `0xFFFF` otherwise |
| 6 | `playerCount` | u8 | 0 to 4 |
| 7 | players | 7 bytes × `playerCount` | See [Player](#player) |
| 7 + 7 × `playerCount` | `entityCount` | u8 | 0 to 64 |
| 8 + 7 × `playerCount` | entities | 20 bytes × `entityCount` | See [Entity](#entity) |

Size: `8 + 7 × playerCount + 20 × entityCount` bytes, at most 1316 bytes. The server never sends more than 64 entities in one SNAPSHOT.

A player who has no life left is still in the players (for the HUD) but its character is no longer in the entities.

##### Player

The score of one player, for the HUD. Offsets are from the start of the player.

| Offset | Field | Type | |
|---|---|---|---|
| +0 | `slot` | u8 | 0 to 3 |
| +1 | `lives` | u8 | Lives left. Always 0 when the match has a time limit (lives are unlimited) |
| +2 | `damage` | u16 | Damage in %. The higher it is, the further the player flies when hit |
| +4 | `wins` | u8 | Rounds won in this match |
| +5 | `skin` | u8 | Character chosen with [PLAYER_READY](#player_ready-0x10), 0 to 3 |
| +6 | `heldItem` | u8 | Item the player holds: index of its definition in `config/items.json`, `0xFF` if none. Only bombs are held |

##### Entity

One thing to draw in the arena. Offsets are from the start of the entity.

| Offset | Field | Type | |
|---|---|---|---|
| +0 | `id` | u32 | Unique while the entity exists. An id MAY be reused after the entity is destroyed |
| +4 | `type` | u8 | [Entity type](#entity-type) |
| +5 | `slot` | u8 | Slot of the player it is (PLAYER) or belongs to (PROJECTILE, BOMB). For an ITEM, index of its definition in `config/items.json`. `0xFF` if none |
| +6 | `state` | u8 | [Entity state](#entity-state), used to pick the animation |
| +7 | `facingLeft` | u8 | 1 if facing left, 0 if facing right |
| +8 | `x` | f32 | Left side, in pixels |
| +12 | `y` | f32 | Top side, in pixels |
| +16 | `width` | u16 | In pixels |
| +18 | `height` | u16 | In pixels |

Example: phase WAITING, 1 player (slot 0, 3 lives, 12 %, 0 wins, skin 0, no item) and 1 platform (id 0, at (240, 560), 800x60):

```
30                                   SNAPSHOT
00 00 FF FF FF                       WAITING, round 0, no winner, no timer
01                                   1 player
   00 03 0C 00 00 00 FF              slot 0, 3 lives, 12 %, 0 wins, skin 0, no item
01                                   1 entity
   00 00 00 00                       id 0
   01 FF 00 00                       PLATFORM, no slot, IDLE, facing right
   00 00 70 43  00 00 0C 44          x = 240.0, y = 560.0
   20 03  3C 00                      800 x 60
```

### Game events

Events are sent once, when they happen. They are for effects and sounds: the SNAPSHOT always carries the real state.

#### PLAYER_DIED (0x40)

Server → client. A player left the arena (ring-out). Sent to every player of the room.

| Offset | Field | Type | |
|---|---|---|---|
| 0 | opcode | u8 | `0x40` |
| 1 | `slot` | u8 | Slot of the player who died |
| 2 | `killer` | u8 | Slot of the last player who hit them, `0xFF` if none (self-destruct) |
| 3 | `livesLeft` | u8 | Lives left in this round. 0 means the player is out until the next round |

If it is lost, the next SNAPSHOT still carries the right `lives`, so the client MUST NOT use PLAYER_DIED to update the HUD.

Example: the player in slot 1 knocked out by slot 0 with 2 lives left gives `40 01 00 02`.

## 7. Enumerations

### Buttons

`buttons` in PLAYER_INPUT. A bit is 1 while the button is held down. Bit 7 MUST be 0.

| Bit | Value | Button | Default key |
|---|---|---|---|
| 0 | `0x01` | LEFT | Left arrow |
| 1 | `0x02` | RIGHT | Right arrow |
| 2 | `0x04` | JUMP | Up arrow |
| 3 | `0x08` | ATTACK (melee) | X |
| 4 | `0x10` | SPECIAL (ranged) | C |
| 5 | `0x20` | SHIELD (held on the ground) | V |
| 6 | `0x40` | DOWN (drop through a one-way platform) | |

These are the keys of our client. Keys are chosen by the client and are not part of the protocol.

### Match phase

| Value | Name | |
|---|---|---|
| 0 | WAITING | Players join and send PLAYER_READY |
| 1 | COUNTDOWN | The match is about to start |
| 2 | FIGHTING | A round is being played |
| 3 | ROUND_OVER | A round has a winner (not used yet) |
| 4 | MATCH_OVER | The match has a winner |

### Entity type

| Value | Name | |
|---|---|---|
| 0 | PLAYER | A character. `slot` is its player |
| 1 | PLATFORM | Ground. The stage is solid. The smaller platforms above it are one-way: characters jump through them from below, land on them from above, and drop through them with DOWN. Projectiles fly through them, rocks break on them. Their number and place depend on the arena of the server (see [Arenas](../Server/Rules.md#arenas)) |
| 2 | PROJECTILE | A ranged attack. `slot` is the player who shot it |
| 3 | ROCK | A falling rock (arena event). `slot` is `0xFF`. See [Match](#match) |
| 4 | ITEM | An item on the ground. `slot` is the index of its definition in `config/items.json`, which gives its `texture`. A player who touches it picks it up |
| 5 | BOMB | A thrown bomb. `slot` is the player who threw it. It explodes on a player or when its fuse ends |

### Entity state

| Value | Name | |
|---|---|---|
| 0 | IDLE | Standing still |
| 1 | RUN | Moving on the ground |
| 2 | JUMP | In the air |
| 3 | ATTACK | Melee attack |
| 4 | SPECIAL | Shooting a projectile, or a charged melee attack |
| 5 | HIT | Stunned after being hit |
| 6 | SHIELD | Shielding on the ground: does not move or attack, every hit is blocked. See [Match rules](../Server/Rules.md#shield) |

## 8. Timing and reliability

UDP may lose, duplicate or reorder datagrams. [Sequence numbers](#sequence-numbers) deal with late and duplicated PLAYER_INPUT and SNAPSHOT. For lost datagrams, the protocol does this:

| Message | If it is lost |
|---|---|
| CONNECT_REQUEST, CREATE_ROOM, JOIN_ROOM | The client resends it until it gets the answer. The server handles repeats safely |
| ROOM_LIST, CONNECT_ACCEPT, CONNECT_REJECT | The client's next resend gets a new answer |
| PLAYER_INPUT | The next one, a frame later, replaces it |
| SNAPSHOT | The next one, a tick later, replaces it. Each one holds the whole state |
| PLAYER_DIED | Only the effect is missed. Lives are in the SNAPSHOT |
| LEAVE_ROOM | The client SHOULD resend it until it gets the ROOM_LIST |
| PLAYER_READY | The client SHOULD resend it until the phase leaves WAITING |
| DISCONNECT, PLAYER_LEFT | The server removes the client after its timeout anyway |

### Rates

| What | Rate |
|---|---|
| SNAPSHOT | 60 per second (every tick) |
| PLAYER_INPUT | Every client frame |
| CONNECT_REQUEST, CREATE_ROOM, JOIN_ROOM resend | Every 0.5 s until answered |

### Timeouts

The server only knows a client is alive because it receives datagrams from it.

| Where the client is | Removed after this long without a datagram |
|---|---|
| In a room | 5 s. The other players receive PLAYER_LEFT |
| In the lobby | 5 s |

A shorter silence (a lag spike, for example) does not take the player out of its match. A client removed by the timeout is forgotten by the server: to come back, it starts again with CONNECT_REQUEST.

## 9. Errors and robustness

The server never trusts what it receives:

- A datagram shorter than 3 bytes (sequence number + opcode) or bigger than 1400 bytes is dropped.
- A message shorter than its opcode needs is dropped. Every read checks the size first, so a short message can never be read past its end.
- A message with an unknown opcode is ignored.
- Bytes after the end of a message are ignored.
- Game messages (PLAYER_READY, PLAYER_INPUT) from a client that is not in a room are ignored.
- The server keeps a limited number of client addresses (32: 8 rooms × 4 players), so a flood of fake clients cannot fill the memory. When the table is full, a new address takes the place of the lobby client silent for the longest: a flood can never push out a player who is in a room.
- Counts are bounded: `roomCount` ≤ 8, `playerCount` ≤ 4, `entityCount` ≤ 64.

A client SHOULD apply the same rules to what it receives:

- Ignore datagrams that do not come from the server address.
- Ignore datagrams shorter than 3 bytes, and messages that are too short or have an unknown opcode, without crashing.

A client is identified only by its IP address and port. There is no authentication, so the protocol MUST NOT be used to carry private data.

## 10. Writing a client

1. Open a UDP socket. Put a [sequence number](#sequence-numbers) in front of every datagram you send, and read it in front of every datagram you receive. Send CONNECT_REQUEST to the server every 0.5 s until a ROOM_LIST arrives.
2. Show the rooms. Send LIST_ROOMS every 1 to 2 s to refresh them and stay known.
3. Send CREATE_ROOM, or JOIN_ROOM with the chosen `id`, every 0.5 s until CONNECT_ACCEPT or CONNECT_REJECT arrives. Keep the `slot`.
4. When the player is ready, send PLAYER_READY.
5. Every frame:
   - read every datagram received, and keep the newest SNAPSHOT;
   - send PLAYER_INPUT with the buttons held;
   - draw the entities of the last SNAPSHOT and the HUD from its players.
6. On quit, send DISCONNECT.

## 11. Implementation status

What the server does today:

| Feature | Status |
|---|---|
| Connection, rooms, inputs, SNAPSHOT, PLAYER_LEFT | Done |
| Sequence numbers | Sent on every datagram, both ways. The server applies its rule on PLAYER_INPUT, our client on SNAPSHOT |
| Match phases, winner, lives or time limit | Done, see [Match rules](../Server/Rules.md). One round per match: ROUND_OVER is not used yet |
| PLAYER_DIED | Defined, not sent yet |
| ROCK entities | Done: one every 4 s while FIGHTING |
| Skins | Done: chosen with PLAYER_READY, sent back in SNAPSHOT |
| ITEM and BOMB entities | Done: read from `config/items.json`, see [Items](../Engine/Items.md) |
