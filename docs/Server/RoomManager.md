# Rooms (multi-instance server)

The server runs several games at the same time, called **rooms**. `RoomManager` receives every packet: it handles the lobby itself (list, create, join, leave) and gives the game packets to the room of each client. Each room is a full `SmashServer` running on its own thread.

For the messages themselves, see [Protocol](../Protocol/Protocol.md). For the socket layer, see [Engine network](../Network/Network.md).

Code: [RoomManager.hpp](../../include/server/room/RoomManager.hpp), [Room.hpp](../../include/server/room/Room.hpp), [src/server/room/](../../src/server/room/)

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
| 3, room manager | `RoomManager::run()` | The list of rooms, the list of clients |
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
| JOIN_ROOM | manager, then room | The manager checks the room exists, has a free place and is WAITING, then gives the room a CONNECT_REQUEST. The room picks a slot and answers CONNECT_ACCEPT |
| LEAVE_ROOM | manager, then room | The manager gives the room a DISCONNECT (the room sends PLAYER_LEFT), then answers with a ROOM_LIST |
| DISCONNECT | manager, then room | Same as LEAVE_ROOM, then the client is forgotten |
| anything else | room | Pushed as it is into the queue of the client's room. Dropped if the client is in the lobby |

The room never knows about the lobby. It receives a CONNECT_REQUEST when a player joins and a DISCONNECT when a player leaves, exactly as when there was only one game. That is why `SmashServer` did not need to change to support rooms.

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
- The manager is the only one that calls `NetworkServer::removeClient()`: on DISCONNECT and on timeout. A room only removes the player from its game. Leaving a room does not mean leaving the server: if the room forgot the address, the client would get a new clientId on its next packet and the manager would lose track of it.

## Room lifecycle

```cpp
struct Room {
    uint8_t id;
    engine::net::PacketsQueue<engine::net::Packet> queue; // in: packets of its players
    SmashServer server;
    std::thread thread;
};
std::vector<std::unique_ptr<Room>> _rooms;
```

- **Created** by CREATE_ROOM. It takes the smallest free id (0 to 7). Its constructor builds the `SmashServer` (its own arena and ECS registry), then starts its thread.
- **Closed** as soon as no client is in it: at every loop of the manager, `removeEmptyRooms()` erases it. The `Room` destructor calls `server.stop()` and joins the thread.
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
| `SmashServer::getPhase()` | Read by the manager to refuse joins once a match started. `_phase` is a `std::atomic` |
| `_rooms`, `_clients` | Only used by the manager thread |
| Each room's world and players | Only used by that room's thread |

## Timeouts

Three timeouts work together. They must stay in this order:

| Constant | Value | Who | What |
|---|---|---|---|
| `SmashServer::TIMEOUT` | 3 s | room | Removes a silent player from the game, sends PLAYER_LEFT |
| `RoomManager::TIMEOUT` | 5 s | manager | Forgets a silent client (lobby or room) and calls `removeClient()` |
| `RoomManager::NETWORK_IDLE_TIMEOUT` | 10 s | network | Given to `NetworkServer`. When the address table is full, forgets addresses silent for that long |

- Room < manager: the room notices first, so the log says "timed out" and the other players get PLAYER_LEFT.
- Manager < network: the network layer never forgets an address the manager still uses.

## Limits

| Constant | Value | |
|---|---|---|
| `RoomManager::MAX_ROOMS` | 8 | One thread per room |
| `SmashServer::MAX_PLAYERS` | 4 | Per room |
| `RoomManager::MAX_CLIENTS` | 32 | `MAX_ROOMS × MAX_PLAYERS`. Given to `NetworkServer`: addresses kept for the **whole server**, lobby included |

## Manager loop

```cpp
while (_running) {
    handlePackets();               // route every received packet
    checkTimeouts();               // forget silent clients
    removeEmptyRooms();            // close rooms nobody is in
    _network.sendPendingPackets(); // ROOM_LIST, CONNECT_REJECT...
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
}
```

The 1 ms sleep keeps the thread from using a full CPU core, and a packet waits at most 1 ms before reaching its room.

## Files

| File | Contents |
|---|---|
| [Room.cpp](../../src/server/room/Room.cpp) | Starts and stops a room's thread |
| [RoomManager.cpp](../../src/server/room/RoomManager.cpp) | Main loop, find / count / close rooms |
| [RoomPackets.cpp](../../src/server/room/RoomPackets.cpp) | Receiving and routing packets, sending ROOM_LIST and CONNECT_REJECT |
| [HandleClients.cpp](../../src/server/room/HandleClients.cpp) | Create, join, leave, disconnect, timeouts |

## How to add a lobby message

Example: a `RENAME_ROOM` message.

1. Add the opcode in the `0x10` range of `OpCode` in [Protocol.hpp](../../include/protocol/Protocol.hpp).
2. Add a `case` for it in `RoomManager::handlePacket()` ([RoomPackets.cpp](../../src/server/room/RoomPackets.cpp)). Without one, the packet would be sent to the client's room.
3. Write the handler in [HandleClients.cpp](../../src/server/room/HandleClients.cpp) and declare it in [RoomManager.hpp](../../include/server/room/RoomManager.hpp).
4. Document the message in [Protocol.md](../Protocol/Protocol.md): opcode table and its own section with offsets and an example.

A message for the game itself (like a new input) needs nothing in the manager: add it to `SmashServer::handlePacket()` and it is routed automatically.
