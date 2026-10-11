# OpCodes Reference

This document defines the binary OpCodes used for UDP communication between the Client and the Server.

## 0x00 to 0x0F : Connection & Lobby Management

| OpCode | Name | Direction | Description |
| :--- | :--- | :--- | :--- |
| `0x01` | `CONNECT_REQUEST` | Client $\rightarrow$ Server | Initial connection request to join a game. |
| `0x02` | `CONNECT_ACCEPT` | Server $\rightarrow$ Client | Connection accepted, returns the local player ID. |
| `0x03` | `DISCONNECT` | Bidirectional | A player leaves or the server closes the connection. |
| `0x04` | `PING` | Bidirectional | Heartbeat to maintain connection. |
| `0x05` | `PONG` | Bidirectional | Heartbeat response to calculate network latency (lag). |

## 0x10 to 0x1F : Game Lifecycle

| OpCode | Name | Direction | Description |
| :--- | :--- | :--- | :--- |
| `0x10` | `ROOM_READY` | Client $\rightarrow$ Server | Client has finished loading assets and is ready. |
| `0x11` | `GAME_START` | Server $\rightarrow$ Client | Triggers the start of the game and level scrolling. |
| `0x12` | `GAME_OVER` | Server $\rightarrow$ Client | Game ended (win/loss), triggers score screen. |

## 0x20 to 0x2F : Player Inputs

| OpCode | Name | Direction | Description |
| :--- | :--- | :--- | :--- |
| `0x20` | `PLAYER_MOVE` | Client $\rightarrow$ Server | Directional inputs (e.g., bitmask for Up/Down/Left/Right). |
| `0x21` | `PLAYER_SHOOT_PRESSED` | Client $\rightarrow$ Server | Start of the shoot button press (charges the beam). |
| `0x22` | `PLAYER_SHOOT_RELEASED`| Client $\rightarrow$ Server | Release of the shoot button (fires charged/normal shot). |

## 0x30 to 0x4F : World Synchronization

| OpCode | Name | Direction | Description |
| :--- | :--- | :--- | :--- |
| `0x30` | `ENTITY_SPAWN` | Server $\rightarrow$ Client | Creates an entity (Ship, Bydo, Missile) with its initial $(X, Y)$ position. |
| `0x31` | `ENTITY_DESTROY` | Server $\rightarrow$ Client | Removes an entity (triggers explosion animation on client). |
| `0x32` | `ENTITY_POSITION_UPDATE`| Server $\rightarrow$ Client | Updates an entity's $(X, Y)$ coordinates or velocity. |
| `0x33` | `ENTITY_HEALTH_UPDATE` | Server $\rightarrow$ Client | Updates health points (for bosses or players). |
| `0x34` | `SCORE_UPDATE` | Server $\rightarrow$ Client | Updates the global or personal score. |