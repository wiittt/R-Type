# Network server (Asio encapsulation)

`NetworkServer` hides Asio from the rest of the server. The game never touches a socket: it only reads and writes `Packet`s in a `PacketsQueue`.
For what is inside the packets, see [Protocol](../Protocol/Protocol.md). For how packets reach the rooms, see [Rooms](RoomManager.md).

Code: [NetworkServer.hpp](../../include/server/NetworkServer.hpp), [networkServer.cpp](../../src/server/networkServer.cpp), [PacketsQueue.hpp](../../include/server/PacketsQueue.hpp)

## How it works

The network layer has one socket and one thread for the whole server, whatever the number of rooms:

- The **network thread** is started by `start()` and runs `io_context::run()`. It receives datagrams, turns each one into a `Packet` tagged with the sender's `clientId`, and pushes it to the **in-queue**.
- The **room manager thread** pops the in-queue and gives each packet to the right room (see [Rooms](RoomManager.md)).
- Every **room thread** and the room manager push their answers to the **out-queue**, then call `sendPendingPackets()`.
- Each queue has its own mutex. `popAll...` swaps out the whole queue at once, so the lock is only held for a moment.

## Usage

```cpp
PacketsQueue<smashPacket::Packet> queue;
NetworkServer server(port, queue); // throws if the port is already in use
server.start();

while (running) {
    for (auto &packet : queue.popAllInQueue()) {
        // packet.getClientId() = who sent it
    }
    queue.pushToOutQueue(reply); // reply.getClientId() = who receives it
    server.sendPendingPackets();
}
server.stop(); // also called by the destructor
```

## API

| Method | Called from | What it does |
|---|---|---|
| `NetworkServer(port, queue)` | main | Opens a UDP IPv4 socket on `port`. Throws if the port is taken. |
| `start()` | main | Starts the network thread. Calling it twice does nothing. |
| `stop()` | main | Stops Asio and joins the network thread. Calling it twice does nothing. |
| `sendPendingPackets()` | room manager, rooms | Empties the out-queue and sends every packet to its client. Safe to call from several threads at once. |
| `removeClient(id)` | room manager only | Forgets a client and frees its place in the table. |
| `getStats()` | any thread | Returns the counters (see [Stats](#stats)). |

## Client IDs

UDP has no connections, so the server recognises a client by its address (IP + port):

- The first datagram from a new address gives it a new `clientId` (0, 1, 2…). IDs are never reused.
- Up to `MAX_CLIENTS` (currently 4, for the whole server) addresses are kept. It must be raised to fill several rooms. When the table is full, addresses silent for more than `CLIENT_IDLE_TIMEOUT` (10 s) are forgotten to make room; if none are, datagrams from the new address are dropped.
- Any address that sends something gets an ID, even one the game never accepts. The room manager calls `removeClient(id)` for every client it drops (DISCONNECT, timeout) so its place is freed at once. Rooms never call it: a player leaving a room stays connected to the server. The manager's timeout (5 s) must stay shorter than `CLIENT_IDLE_TIMEOUT`, or a client could be forgotten while still in use.
- To send a last message before removing a client, push it, call `sendPendingPackets()`, *then* `removeClient()`. Both run on the network thread in that order.

The ID table is only used by the network thread. `sendPendingPackets()` and `removeClient()` do not touch it directly: they hand the work to the network thread with `asio::post`. That is why the table needs no mutex.

## Limits and dropped packets

| Rule | Why |
|---|---|
| A datagram must be 1 to 1400 bytes (`MAX_PACKET_SIZE`) | 1400 stays under the usual 1500-byte MTU, so packets are never split by IP. |
| The receive buffer is 1401 bytes | On Linux, a datagram bigger than the buffer is silently cut. If 1401 bytes arrive, it was too big, so it is dropped. |
| Outgoing packets that are empty or over 1400 bytes are not sent | Same limit in both directions. |
| `connection_reset` and `message_size` errors are ignored | Windows reports them when a client closes or sends a datagram that is too big. They are not real failures. |

A dropped packet only increases `packetsDropped`: the server keeps running. The network thread also catches exceptions, so one bad packet cannot crash the server.

## Stats

`getStats()` returns a `NetworkStats` copy. The counters are atomic, so any thread can read them (for example, for a lag meter).

| Field | Meaning |
|---|---|
| `packetsIn` / `bytesIn` | Datagrams received and pushed to the in-queue |
| `packetsOut` / `bytesOut` | Datagrams actually sent |
| `packetsDropped` | Datagrams thrown away: wrong size, table full, unknown client, send error |
