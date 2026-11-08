# Server: technical choices

Why the server is built the way it is: the library, the transport, the threads and the protocol. Each choice lists the options we compared and what it costs us.

How it works is described elsewhere: [Engine network](../Network/Network.md), [Rooms](../Server/RoomManager.md), [Protocol](../Protocol/Protocol.md), [Match rules](../Server/Rules.md).

## Summary

| Topic | Choice | Main reason |
| --- | --- | --- |
| Network library | Asio (standalone, 1.38.2) | Same code on Linux and Windows, no Boost, asynchronous I/O |
| Transport | UDP | A late game state is useless: no waiting for lost packets |
| Game model | Authoritative server | Players cannot cheat, one source of truth |
| State sent | Full snapshot every tick | A lost snapshot is replaced by the next one |
| Encoding | Binary, little-endian, no padding | Small, fast to read, easy to check |
| Threads | `std::thread`: one network thread, one lobby thread, one thread per room | Rooms run side by side and one crash stays in its room |
| Sharing between threads | Queues with a mutex | No data shared without a lock, no lock held for long |
| Game loop | Fixed step, 60 ticks per second | Same physics whatever the machine |
| Game code | The engine's ECS, shared with the client | One implementation of the physics |
| Configuration | JSON (nlohmann_json) | Readable, and every key is checked |
| Build | CMake + Conan | Same dependencies on Linux and Windows |

## Network library: Asio

| Option | For | Against |
| --- | --- | --- |
| **Asio standalone** (chosen) | Cross-platform (Linux epoll, Windows IOCP behind the same API). Header-only. Asynchronous model (`io_context`, `async_receive_from`, `post`). In Conan Center. Base of the C++ Networking TS, so well known and documented | Templates make compile errors long. The asynchronous model takes time to learn |
| Boost.Asio | Same API | Pulls Boost into the build for one library |
| Raw sockets (BSD / Winsock) | No dependency | Two code paths (`#ifdef _WIN32`), `WSAStartup`, different error codes. Polling and threads to write ourselves |
| SFML Network | Already used by the client | The server would depend on SFML (it is built without it today). Blocking or selector API only |
| ENet | Reliable UDP ready to use | Brings its own protocol and connection model: less control over what goes on the wire |

Asio is **wrapped by the engine** (`engine_network`): the server and the client only see `Packet`, `NetworkServer` and `NetworkClient`. Only that library links Asio. Changing the library later would only touch `src/engine/network/`.

What Asio gives us in practice:

- **One network thread** runs `io_context::run()`. It receives every datagram with `async_receive_from` and sends with `async_send_to`.
- **No mutex around the address table:** other threads hand work to the network thread with `asio::post`, so only that thread touches the table.
- **Windows behaviour handled in one place:** Windows reports `connection_reset` on a UDP socket when a client closed its port. The engine ignores it and keeps receiving ([Network.md](../Network/Network.md#limits-and-dropped-packets)). The server is tested with Visual Studio and runs on Windows.

## Transport: UDP rather than TCP

| | TCP | UDP (chosen) |
| --- | --- | --- |
| Lost packet | Every later packet waits for it to be sent again (head-of-line blocking) | The next one arrives as usual |
| Order, duplicates | Guaranteed | To handle ourselves |
| Message boundaries | A byte stream: messages must be cut out | One datagram is one message |
| Connection | Kept by the system | To handle ourselves (address = client) |

In a fighting game, a state 100 ms late is worth nothing: the player wants the newest one. With TCP, one lost packet freezes all those behind it. With UDP we only pay for what we need:

- **Order and duplicates:** a 2-byte sequence number on every datagram. A late or duplicated SNAPSHOT or PLAYER_INPUT is dropped ([Protocol](../Protocol/Protocol.md#sequence-numbers)).
- **Loss:** each message has its own rule. SNAPSHOT and PLAYER_INPUT are replaced by the next one. Requests (CONNECT_REQUEST, CREATE_ROOM, JOIN_ROOM) are resent by the client every 0.5 s, and the server answers repeats safely ([Timing and reliability](../Protocol/Protocol.md#8-timing-and-reliability)).
- **Connections:** a client is its address (IP + port). It is forgotten after 5 s of silence.
- **No IP fragmentation:** datagrams are at most 1400 bytes, under the usual 1500-byte MTU.

## Game model: authoritative server

The client only sends the buttons pressed (1 byte). The server runs the physics, the hits, the KOs and the match, and sends back the state. The client draws it and decides nothing.

- **For:** a modified client cannot teleport or change its damage. Every player sees the same game. Only the server has game logic to debug.
- **Against:** a button takes one round trip to show on screen, since there is no client-side prediction. On a local network (a few ms) it does not show. Over the internet, prediction would be the next step.
- To hide the 60 Hz steps, the client draws its entities **between the last two positions** it received (interpolation, [Renderer](../Engine/Renderer.md)).

## State sent: a full snapshot every tick

The server sends the **whole state** of the room (phase, players, entities) 60 times per second, not only what changed.

| Option | For | Against |
| --- | --- | --- |
| **Full snapshot** (chosen) | A lost snapshot costs nothing: the next one holds everything. No acknowledgment, no history per client | More bytes |
| Delta (changes only) | Fewer bytes | Needs to know what each client received, so acknowledgments and a history. A lost delta breaks the next ones |

The size stays small because the game is small:

| | Size |
| --- | --- |
| One SNAPSHOT | 8 bytes + 7 per player + 1 + 20 per entity, + 2 for the sequence number |
| Usual fight (4 players, 11 entities) | 259 bytes, so about 15 KB/s per client and 62 KB/s for a full room |
| Largest possible (4 players, 64 entities) | 1318 bytes, under the 1400-byte limit |
| One PLAYER_INPUT | 4 bytes, so about 240 B/s per client at 60 frames per second |

## Encoding: binary

Fields are raw bytes one after the other, little-endian, with no padding ([Data types](../Protocol/Protocol.md#2-data-types-and-encoding)).

- **Rather than text (JSON):** a player is 7 bytes instead of about 80 characters, and reading it needs no parser.
- **Safe to read:** every read checks the size first (`Packet::decodeData` throws when the message is too short). A short or broken message is dropped and the server keeps running ([Errors and robustness](../Protocol/Protocol.md#9-errors-and-robustness)).
- **Limit:** values are copied as they are in memory, so the encoding is little-endian because x86-64 Linux and Windows are. A big-endian machine would need byte swapping in `Packet`.

## Threads

| Thread | Runs | Why its own thread |
| --- | --- | --- |
| Main | Waits for Ctrl+C, then stops everything | Clean shutdown |
| Network | Asio: receives and sends every datagram | Never blocked by the game |
| Room manager | The lobby, and gives each packet to the room of its client | Lobby answers do not wait for a game tick |
| One per room (8 at most) | The game loop of that room | Rooms run side by side and use several cores |

- **`std::thread`** rather than a thread pool or a library: the standard library is enough for a small, fixed number of threads, and works the same on every compiler. A library (Boost.Thread, TBB) would add a dependency for nothing we need.
- **One room per thread** keeps each room's world (its ECS registry) on a single thread: the game code needs no lock at all.
- **A crash stays in its room:** an exception in a room is caught and printed (`Room N crashed`), the other rooms and the lobby go on.
- **One socket for every room:** clients always talk to port 4242 and never need to know where a room lives. One network thread is enough for 8 rooms.

## Sharing between threads: queues

Threads never share game data. They pass `Packet`s through `PacketsQueue`, a queue with a mutex:

- `receiveAll()` swaps the whole queue for an empty one, so the lock is held for a moment only, not while the game handles the packets.
- Each direction has its own queue and its own mutex, so receiving never waits for sending.
- Counters read from several threads (network stats, the phase of a room read by the lobby) are `std::atomic`.

A lock-free queue would be faster, but a few hundred packets per second do not need it, and a mutex is much easier to get right.

## Game loop: fixed step

Each room advances the game in steps of exactly 1/60 s (`fixed_timestep`). If the thread was late, it runs several steps in a row to catch up.

- **Same result on every machine:** the physics (gravity, jumps, knockback) does not depend on how fast the server is.
- **60 per second** matches the screen rate of the client, and one snapshot is sent per tick.
- Between ticks the thread sleeps, so an idle server uses almost no CPU.

## Game code: the engine's ECS

The server runs the game with the same ECS and the same systems as the engine (`engine_core` and `smash_game`): physics, collisions, KOs, items. The server only adds what belongs to it: the match rules, the combat, who is in the room.

- There is only one physics implementation, and it is tested by the engine tests (`tests/`).
- The server builds without SFML: the engine core has no graphics code ([Architecture](../Engine/Architecture.md)).

## Configuration: JSON

Match rules (`config/rules.json`) and items (`config/items.json`) are JSON files read with nlohmann_json when the server starts.

- Anyone can change a rule without compiling.
- **Strict:** an unknown key, a wrong type or a value out of range stops the server with exit code 84 and a message naming the key. A typo is never ignored silently.
- nlohmann_json is header-only, very common, and in Conan Center. Only the files that read the configuration include it.

## Build: CMake and Conan

- **CMake** generates Makefiles on Linux and a Visual Studio solution on Windows from the same files.
- **Conan 2** installs Asio, SFML and nlohmann_json at a fixed version on both systems, so nobody installs them by hand. `build.sh` and `build.bat` run both ([README](../../README.md#build)).
- **Server only:** `-DBUILD_CLIENT=OFF` builds the server without SFML, for example on a machine with no screen.

## Robustness and security

The server never trusts what it receives ([Errors and robustness](../Protocol/Protocol.md#9-errors-and-robustness)):

- Every size is checked: datagrams (3 to 1400 bytes), messages, counts in a message.
- The address table holds 32 clients at most (8 rooms × 4 players), so a flood of fake addresses cannot fill the memory. Players in a room are pinned and never pushed out by a flood.
- A silent client is removed after 5 s, so a crashed client does not keep its place.
- What is not done: there is no authentication and no encryption. A client is only its address, so the protocol must not carry private data.
