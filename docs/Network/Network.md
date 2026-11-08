# Engine network (Asio encapsulation)

**Rule: the client and the server never make network calls themselves. Everything goes through the engine.**
The game only builds `Packet`s and hands them to the engine, and reads the `Packet`s the engine received. Sockets, addresses, threads and Asio stay inside the engine.
For what is inside the packets (opcodes, snapshot), see [Protocol](../Protocol/Protocol.md): that part belongs to the game. For how the Smash server shares one `NetworkServer` between several games, see [Rooms](../Server/RoomManager.md).

| Engine (`engine_network`, `include/engine/network/`) | Game |
|---|---|
| `Packet`: bytes + `clientId` + sequence number, encode / decode | `protocol/Protocol.hpp`: opcodes, `Snapshot`, `Button` |
| `PacketsQueue`: thread-safe queue | `SmashServer`: what each opcode does |
| `NetworkServer`: UDP server, network thread, address ↔ `clientId` table | `client/ClientMessages.hpp`: the messages the client sends |
| `NetworkClient`: UDP client for one server | `SmashRoomRules`: lobby opcodes, limits and join rule given to `RoomManager` |
| `RoomManager<Rules>`: lobby, rooms, who is in which room (see [Rooms](../Server/RoomManager.md)) | The game's own timeout (`SmashRoomRules::TIMEOUT`) |

Everything is in the `engine::net` namespace. In CMake, only `engine_network` links Asio; `r-type_client` and `r-type_server` link `engine_network`.

Code: [Packet.hpp](../../include/engine/network/Packet.hpp), [PacketsQueue.hpp](../../include/engine/network/PacketsQueue.hpp), [NetworkServer.hpp](../../include/engine/network/NetworkServer.hpp), [NetworkClient.hpp](../../include/engine/network/NetworkClient.hpp)

## Sequence numbers

The engine puts a 2-byte sequence number in front of every datagram, in both directions, and removes it on arrival. It knows nothing about the game's messages, so the game never writes or reads these bytes: `Packet::getData()` and `decodeData()` start at the game's own data.

```cpp
for (engine::net::Packet &packet : network.receiveAll()) {
    // the game can drop what arrived too late, only for the messages where it makes sense
    if (engine::net::isNewerSequence(packet.getSequence(), lastSequence))
        lastSequence = packet.getSequence();
}
```

| What | Where |
|---|---|
| `Packet::toDatagram()`, `Packet::fromDatagram()` | Add and remove the number |
| `isNewerSequence(a, b)` | Compares two numbers, handles the counter going back to 0 after 65535 |
| `Packet::getSequence()` | The number of a received packet. A packet the game builds itself has 0 |
| `ClientEntry::nextSequence` | Counter of the server, one per client |
| `NetworkClient::_nextSequence` | Counter of the client |

The engine does not drop late or duplicated packets itself: whether that is right depends on the message. A late input is useless, but a late "player left" still has to be read. The rules used by the Smash game are in [Protocol](../Protocol/Protocol.md#sequence-numbers).

On the server, the number is written on the network thread, when the datagram leaves. Several threads can send to the same client (the `RoomManager` and a room), so numbering there means the numbers follow the real sending order, with no mutex around the counter.

## Server

### How it works

The server runs on two threads that share one `PacketsQueue`, owned by `NetworkServer`:

- The **network thread** is started by `start()` and runs `io_context::run()`. It receives datagrams, turns each one into a `Packet` tagged with the sender's `clientId`, and pushes it to the **in-queue**.
- The **game thread** calls `receiveAll()` (pops the in-queue), updates the game, calls `send()` for its answers (pushes to the **out-queue**), then calls `sendPendingPackets()`.
- Each queue has its own mutex. `receiveAll()` swaps out the whole queue at once, so the lock is only held for a moment.

In the Smash server, the "game thread" above is split: the `RoomManager` thread is the only one that calls `receiveAll()`, and it gives each packet to the room of its client. Every room thread calls `send()` and `sendPendingPackets()` for its own answers. Both are safe to call from several threads at once: they only push to or pop the mutex-protected out-queue, then hand the sends to the network thread.

### Usage

```cpp
engine::net::NetworkServer server(port, maxClients, idleTimeout); // throws if the port is already in use
server.start();

while (running) {
    for (engine::net::Packet &packet : server.receiveAll()) {
        // packet.getClientId() = who sent it
    }
    server.send(reply); // reply.getClientId() = who receives it
    server.sendPendingPackets();
}
server.stop(); // also called by the destructor
```

### API

| Method | Called from | What it does |
|---|---|---|
| `NetworkServer(port, maxClients, idleTimeout)` | main | Opens a UDP IPv4 socket on `port`. Throws if the port is taken. |
| `start()` | main | Starts the network thread. Calling it twice does nothing. |
| `stop()` | main | Stops Asio and joins the network thread. Calling it twice does nothing. |
| `receiveAll()` | one game thread (the `RoomManager`) | Every packet received since the last call. |
| `send(packet)` | any game thread | Queues `packet` for `packet.getClientId()`. It leaves at the next `sendPendingPackets()`. |
| `sendPendingPackets()` | any game thread | Sends every queued packet to its client. |
| `removeClient(id)` | game thread (the `RoomManager` only) | Forgets a client and frees its place in the table. |
| `setPinned(id, pinned)` | game thread (the `RoomManager` only) | A pinned client is never forgotten to make room for a new address. The `RoomManager` pins the players in a room. |
| `getStats()` | any thread | Returns the counters (see [Stats](#stats)). |

### Client IDs

UDP has no connections, so the server recognises a client by its address (IP + port):

- The first datagram from a new address gives it a new `clientId` (0, 1, 2…). IDs are never reused.
- Up to `maxClients` addresses are kept (the Smash server passes `RoomManager<SmashRoomRules>::MAX_CLIENTS`: 8 rooms × 4 players, so 32, lobby included). When the table is full, addresses silent for more than `idleTimeout` are forgotten to make room. If none are, the **unpinned** client silent for the longest is forgotten (see `setPinned()`). Only if every client is pinned are datagrams from the new address dropped. So a flood of datagrams from many addresses can only push out lobby clients, never a player in a room.
- Any address that sends something gets an ID, even one the game never accepts. The game must still call `removeClient(id)` for every client it drops so its place is freed at once. In the Smash server only the `RoomManager` calls it (DISCONNECT, timeout): a player leaving a room stays connected to the server, so rooms never call it.
- The game's own timeouts must stay shorter than `idleTimeout`, or a client could be forgotten while still in use. The Smash server passes `SmashRoomRules::NETWORK_IDLE_TIMEOUT` (10 s); its own timeout is 5 s, in the `RoomManager` (rooms have none).
- To send a last message before removing a client, call `send()`, `sendPendingPackets()`, *then* `removeClient()`. Both run on the network thread in that order.

The ID table is only used by the network thread. `sendPendingPackets()`, `removeClient()` and `setPinned()` do not touch it directly: they hand the work to the network thread with `asio::post`. That is why the table needs no mutex.

### Limits and dropped packets

| Rule | Why |
|---|---|
| A datagram must be 3 to 1400 bytes (`MIN_PACKET_SIZE`, `MAX_PACKET_SIZE`, in `Packet.hpp`) | 3 is the sequence number + at least 1 byte of data. 1400 stays under the usual 1500-byte MTU, so packets are never split by IP. The client uses the same limits. |
| The receive buffer is 1401 bytes | On Linux, a datagram bigger than the buffer is silently cut. If 1401 bytes arrive, it was too big, so it is dropped. |
| Outgoing packets that are empty, or over 1400 bytes with their sequence number, are not sent | Same limit in both directions. |
| `connection_reset` and `message_size` errors are ignored | Windows reports them when a client closes or sends a datagram that is too big. They are not real failures. |

A dropped packet only increases `packetsDropped`: the server keeps running. The network thread also catches exceptions, so one bad packet cannot crash the server.

### Stats

`getStats()` returns a `NetworkStats` copy. The counters are atomic, so any thread can read them (for example, for a lag meter).

| Field | Meaning |
|---|---|
| `packetsIn` / `bytesIn` | Datagrams received and pushed to the in-queue |
| `packetsOut` / `bytesOut` | Datagrams actually sent |
| `packetsDropped` | Datagrams thrown away: wrong size, table full of pinned clients, unknown client, send error |

## Client

`NetworkClient` has no thread: the game reads the received packets itself, once per frame.

```cpp
engine::net::NetworkClient network;
if (!network.connect(host, port)) // resolves the server and opens the socket
    return 1;

while (running) {
    for (engine::net::Packet &packet : network.receiveAll()) {
        // only packets from our server, never blocks
    }
    network.send(packet); // sent right away
}
network.close(); // also called by the destructor
```

| Method | What it does |
|---|---|
| `connect(host, port)` | Resolves the server and opens a UDP socket. Returns `false` if it fails. |
| `send(packet)` | Sends the packet to the server right away. Does nothing before `connect`. |
| `receiveAll()` | Every packet arrived from the server since the last call. Packets from other addresses are ignored. |
| `close()` | Closes the socket. Calling it twice does nothing. |

The engine does not know the game's messages, so `close()` does not tell the server that we leave. The Smash client calls `sendDisconnect(network)` ([ClientMessages.hpp](../../include/client/ClientMessages.hpp)) before `close()`.
