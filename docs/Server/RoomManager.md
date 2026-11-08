# Rooms (multi-instance server)

The server runs several games at the same time, called **rooms**. `RoomManager` receives every packet: it handles the lobby itself (list, create, join, leave) and gives the game packets to the room of each client. Each room is a full game (`SmashServer`) running on its own thread.

`RoomManager` is part of the **engine** (`engine::net::RoomManager<Rules>`, a template). It knows nothing about the Smash game: the game gives it a small `Rules` struct with its opcodes, limits and join rule (see [Rules](#rules)). Another game built on the engine gets lobby and rooms by writing its own `Rules`.

For the messages themselves, see [Protocol](../Protocol/Protocol.md). For the socket layer, see [Engine network](../Network/Network.md).

Code:

- Engine: [RoomManager.hpp](../../include/engine/network/room/RoomManager.hpp), [Room.hpp](../../include/engine/network/room/Room.hpp), [include/engine/network/room/](../../include/engine/network/room/)
- Smash: [SmashRoomRules.hpp](../../include/server/room/SmashRoomRules.hpp), used in [server.cpp](../../src/server/server.cpp): `engine::net::RoomManager<SmashRoomRules>`

## Rules

Everything the engine needs to know about the game:

| Member | Smash value | Used for |
|---|---|---|
| `using Game` | `SmashServer` | What runs in each room |
| `using RoomInfo` | `smashPacket::RoomInfo` | One entry of the room list |
| `MAX_ROOMS` | 8 | Rooms at the same time (one thread each) |
| `MAX_PLAYERS` | 4 | Players per room |
| `TIMEOUT` | 5 s | A silent client (lobby or room) is forgotten after it. The only client timeout: rooms have none |
| `NETWORK_IDLE_TIMEOUT` | 10 s | Given to `NetworkServer`. Checked at compile time to be longer than `TIMEOUT` |
| `CONNECT`, `LIST_ROOMS`, `ROOM_LIST`, `CREATE_ROOM`, `JOIN_ROOM`, `LEAVE_ROOM`, `DISCONNECT`, `REJECT` | Smash opcodes (`CONNECT_REQUEST`, …, `CONNECT_REJECT`) | Lobby messages the manager answers itself |
| `ROOM_JOIN`, `ROOM_LEAVE` | `CONNECT_REQUEST`, `DISCONNECT` | Given to a room when a client joins or leaves it |
| `joinable(game)` | phase is WAITING | Can a new player join this room now |
| `roomInfo(id, players, game)` | `{id, players, phase}` | One entry of ROOM_LIST |
| `writeRoomList(packet, rooms)` | `smashPacket::writeRoomList` | Writes ROOM_LIST after its opcode |

The game itself (`Game`) only needs:

```cpp
Game(engine::net::PacketsQueue<engine::net::Packet> &roomQueue, engine::net::NetworkServer &network);
void run();  // the game loop, on the room thread
void stop(); // called from the manager thread
```

The game reads its packets from the in-queue of `roomQueue`. When it refuses a client by itself (for Smash: the match started between the manager's check and the join), it pushes a packet holding `Rules::ROOM_LEAVE` for that client to the **out-queue** of `roomQueue`. The manager reads it in `handleRoomMessages()` and puts the client back in the lobby, so both always agree on who is in the room.

Because the opcodes come from `Rules`, the wire protocol did not change when the manager moved to the engine.

## Threads

```
                 ┌───────────────────────────┐
  UDP :4242 ───► │ engine::net::NetworkServer│  thread 2
                 │ one socket for every room │
                 └─────┬───────────────▲─────┘
        receiveAll()   │               │  send()
       (every packet)  ▼               │  (every answer)
                 ┌───────────────────────────┐
                 │ RoomManager               │  thread 3
                 │ lobby + clientId → room   │
                 └──┬─────────┬─────────┬────┘
        room queues │         │         │
                    ▼         ▼         ▼
              ┌────────┐ ┌────────┐ ┌────────┐
              │ Room 0 │ │ Room 1 │ │ Room 2 │   threads 4+
              │ Smash  │ │ Smash  │ │ Smash  │   (one per room)
              │ Server │ │ Server │ │ Server │
              └────────┘ └────────┘ └────────┘
                 rooms send their answers with NetworkServer::send()
```

| Thread | Runs | Owns |
|---|---|---|
| 1, main ([server.cpp](../../src/server/server.cpp)) | Waits for Ctrl+C, then stops everything | The `NetworkServer` and the `RoomManager` |
| 2, network | The engine's `NetworkServer`: receives and sends datagrams | The socket, its queues, the address ↔ clientId table |
| 3, room manager | The engine's `RoomManager::run()` | The list of rooms, the list of clients |
| 4 and more | `SmashServer::run()` of one room | That room's world (ECS registry) and players |

Why one socket for every room instead of one per room:

- The client always talks to the same port. It does not need to know where a room lives.
- One network thread is enough for every room.

## Packet routing

Every packet goes through the manager first:

| Opcode | Handled by | What happens |
|---|---|---|
| CONNECT_REQUEST, LIST_ROOMS | manager | Answers with a ROOM_LIST |
| CREATE_ROOM | manager | Creates a room, then joins it like JOIN_ROOM |
| JOIN_ROOM | manager, then room | The manager checks the room exists, has a free place and is WAITING, then gives the room a CONNECT_REQUEST. The room picks a slot and answers CONNECT_ACCEPT. If the match started meanwhile, the room answers CONNECT_REJECT and tells the manager, which puts the client back in the lobby |
| LEAVE_ROOM | manager, then room | The manager gives the room a DISCONNECT (the room sends PLAYER_LEFT), then answers with a ROOM_LIST |
| DISCONNECT | manager, then room | Same as LEAVE_ROOM, then the client is forgotten |
| anything else | room | Pushed as it is into the queue of the client's room. Dropped if the client is in the lobby |

The room never knows about the lobby. It receives `Rules::ROOM_JOIN` (CONNECT_REQUEST for Smash) when a player joins and `Rules::ROOM_LEAVE` (DISCONNECT) when a player leaves, exactly as when there was only one game. That is why `SmashServer` did not need to change to support rooms.

When the manager hands a received packet to a room, it calls `packet.resetOffset()` first, so the room reads it again from the opcode.

## Clients

The manager keeps one entry per known client:

```cpp
struct Client {
    int room = -1;        // -1: in the lobby
    std::chrono::steady_clock::time_point lastSeen;
};
std::unordered_map<int, Client> _clients; // key: clientId given by NetworkServer
```

- Any packet makes the client known and updates `lastSeen`.
- The manager is the only one that decides who is in which room. The number of players shown in ROOM_LIST is counted from this map.
- A client in a room is **pinned** in `NetworkServer` (`setPinned(id, true)` in `joinRoom()`, `false` in `leaveRoom()`). When the address table is full, the network forgets the unpinned client silent for the longest, never a player: a flood of datagrams from many addresses cannot push a player out. The manager does the same with its own map: past `MAX_CLIENTS`, `checkTimeouts()` forgets the lobby clients silent for the longest.
- The manager is the only one that calls `NetworkServer::removeClient()`: on DISCONNECT, on timeout, and for the lobby clients forgotten past `MAX_CLIENTS`. A room only removes the player from its game. Leaving a room does not mean leaving the server: if the room forgot the address, the client would get a new clientId on its next packet and the manager would lose track of it.

## Room lifecycle

```cpp
template <typename Game>
struct Room {
    uint8_t id;
    PacketsQueue<Packet> queue; // in: packets of its players, out: clients the room refused
    Game game;
    std::thread thread;
};
std::vector<std::unique_ptr<Room<Game>>> _rooms;
```

- **Created** by CREATE_ROOM. It takes the smallest free id (0 to `MAX_ROOMS - 1`). Its constructor builds the game (for Smash: its own arena and ECS registry), then starts its thread.
- **Closed** as soon as no client is in it: at every loop of the manager, `removeEmptyRooms()` erases it. The `Room` destructor calls `game.stop()` and joins the thread.
- **All closed** when the server stops: `RoomManager::run()` clears the list before it returns.

Rooms are stored as `unique_ptr` because the room thread uses the address of its `Room`. The vector can grow or erase elements without ever moving a room.

Each room reads only its own `queue`, and sends its answers with `NetworkServer::send()`. `SmashServer` takes both:

```cpp
SmashServer(engine::net::PacketsQueue<engine::net::Packet> &roomQueue, // packets the manager gives to this room
            engine::net::NetworkServer &network);                      // to send the answers
```

## Thread safety

| Shared thing | Why it is safe |
|---|---|
| `NetworkServer::receiveAll()` | Only called by the manager |
| Room queues | `PacketsQueue` locks a mutex on every push and pop |
| `NetworkServer::send()`, `sendPendingPackets()` | Called by the manager and by every room. They only push to or pop the out-queue (mutex) and post the sends to the network thread |
| `Rules::joinable()`, `Rules::roomInfo()` | Called by the manager on a game running in another thread. For Smash they only read `SmashServer::getPhase()`, and `_phase` is a `std::atomic` |
| `_rooms`, `_clients` | Only used by the manager thread |
| Each room's world and players | Only used by that room's thread |

## Timeouts

Two timeouts work together. They must stay in this order:

| Constant | Value | Who | What |
|---|---|---|---|
| `SmashRoomRules::TIMEOUT` | 5 s | manager | Forgets a silent client (lobby or room): gives its room a DISCONNECT (the room sends PLAYER_LEFT), then calls `removeClient()` |
| `SmashRoomRules::NETWORK_IDLE_TIMEOUT` | 10 s | network | Given to `NetworkServer`. When the address table is full, forgets addresses silent for that long |

- Rooms have no timeout of their own. A shorter room timeout removed a player silent for a few seconds from the game while the manager kept it in the room: its inputs were still routed to the room, which ignored them, and the client stayed frozen. With a single timeout, the manager and the rooms always agree.
- Manager < network: the network layer never forgets an address the manager still uses. Checked by a `static_assert` in the engine's `RoomManager`, for every game.

## Limits

| Constant | Value | |
|---|---|---|
| `SmashRoomRules::MAX_ROOMS` | 8 | One thread per room |
| `SmashRoomRules::MAX_PLAYERS` | 4 | Per room, `SmashServer::MAX_PLAYERS` |
| `RoomManager<Rules>::MAX_CLIENTS` | 32 | `MAX_ROOMS × MAX_PLAYERS`. Given to `NetworkServer`: addresses kept for the **whole server**, lobby included. Players are pinned, lobby clients can be forgotten to make room (see [Clients](#clients)) |

## Manager loop

```cpp
while (_running) {
    handlePackets();               // route every received packet
    handleRoomMessages();          // clients a room refused go back to the lobby
    checkTimeouts();               // forget silent clients
    removeEmptyRooms();            // close rooms nobody is in
    _network.sendPendingPackets(); // ROOM_LIST, REJECT...
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
}
```

The 1 ms sleep keeps the thread from using a full CPU core, and a packet waits at most 1 ms before reaching its room.

## Files

Templates live in headers, so the engine part is header-only: `.hpp` for the declarations, `.tpp` for the code, like `PacketsQueue`. Nothing to add to CMake.

| File | Contents |
|---|---|
| [Room.hpp](../../include/engine/network/room/Room.hpp) / [Room.tpp](../../include/engine/network/room/Room.tpp) | A room: its queue, its game, starts and stops its thread |
| [RoomManager.hpp](../../include/engine/network/room/RoomManager.hpp) | The class and what `Rules` must provide |
| [RoomManager.tpp](../../include/engine/network/room/RoomManager.tpp) | Main loop, messages from the rooms, find / count / close rooms |
| [RoomPackets.tpp](../../include/engine/network/room/RoomPackets.tpp) | Receiving and routing packets, sending ROOM_LIST and REJECT |
| [HandleClients.tpp](../../include/engine/network/room/HandleClients.tpp) | Create, join, leave, disconnect, timeouts |
| [SmashRoomRules.hpp](../../include/server/room/SmashRoomRules.hpp) | The Smash `Rules` (game side) |

## How to use it for another game

1. Make the game class take `(PacketsQueue<Packet> &roomQueue, NetworkServer &network)` and have `run()` / `stop()`. It reads its packets from `roomQueue` and sends with `network.send()`. If it refuses a client by itself, it pushes a `Rules::ROOM_LEAVE` for it to the out-queue of `roomQueue`.
2. Write its `Rules` struct, like [SmashRoomRules.hpp](../../include/server/room/SmashRoomRules.hpp): its lobby opcodes, limits, `joinable()`, `roomInfo()` and `writeRoomList()`.
3. In its server `main`:

```cpp
using RoomManager = engine::net::RoomManager<MyRules>;

engine::net::NetworkServer network(port, RoomManager::MAX_CLIENTS, MyRules::NETWORK_IDLE_TIMEOUT);
RoomManager rooms(network);
network.start();
rooms.run(); // or on its own thread, like server.cpp
```

## How to add a lobby message

Example: a `RENAME_ROOM` message. Lobby messages are handled by the engine, so this changes the engine for every game:

1. Add the opcode to the game's protocol ([Protocol.hpp](../../include/protocol/Protocol.hpp), `0x10` range) and to its `Rules` ([SmashRoomRules.hpp](../../include/server/room/SmashRoomRules.hpp)).
2. Add a `case Rules::RENAME_ROOM` in `RoomManager::handlePacket()` ([RoomPackets.tpp](../../include/engine/network/room/RoomPackets.tpp)). Without one, the packet would be sent to the client's room.
3. Write the handler in [HandleClients.tpp](../../include/engine/network/room/HandleClients.tpp), declare it in [RoomManager.hpp](../../include/engine/network/room/RoomManager.hpp), and add `RENAME_ROOM` to the list of what `Rules` must provide there.
4. Document the message in [Protocol.md](../Protocol/Protocol.md): opcode table and its own section with offsets and an example.

A message for the game itself (like a new input) needs nothing in the manager: add it to `SmashServer::handlePacket()` and it is routed automatically.
