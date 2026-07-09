# Battleship Game

A real-time, network-multiplayer and local hotseat Battleship game built with **C++** and **SFML**. The project features robust concurrent game loop architectures, automatic network discoverability, active disconnection grace periods, and asynchronous state synchronization.

![battle phase of the game](images/image.png)

---

## Game Description

This project is a digital implementation of the classic tactical board game **Battleship**. Players place their fleet of ships on a 10x10 grid dynamically or randomly. Once both players are ready, they enter the battle phase, taking turns firing shots at the enemy's hidden board. 

### Key Features:
* **Local Mode (Hotseat):** Play with a friend locally on the same machine, utilizing an automated binary local save/resume system.
* **Network Mode (Multiplayer):** Connect with a remote player via automatic LAN UDP Discovery or direct IP connection.
* **Asynchronous Reconnection:** Features an elite 30-second reconnection grace period. If a client crashes or drops connection, the match is paused, a visual countdown timer displays for the host, and the game state synchronizes seamlessly upon client rejoin.
* **Responsive UI:** Dynamic mouse hover positioning, scaled text rendering, and multi-resolution/fullscreen layout safety metrics mapping coordinates correctly.

---

## Table of Contents
1. Introduction & Architectural Overview
2. Project File Structure & Directory Mapping
3. Concurrency and Multi-Thread Asynchronous Runtime
4. Network Serialization and Protocol Mapping
5. External Frameworks & Build Requirements
6. Graphical User Interface & Visual Synchronization Metrics
7. Group Contributions & Roles

---

### 1. Introduction & Architectural Overview

* **Project Intent:** A cross-platform desktop realization of the classic 10x10 grid tactical game, Battleship, implementing both local Hotseat play and network multiplayer capabilities.
* **Design Philosophy:** The game separates graphical state representation (using SFML objects mapped to coordinate bounds) from backend data rules engines to prevent synchronization blocking or logic invalidation during real-time multiplayer.
* **The Hard Reconnect Subsystem:** A centralized fault-tolerance protocol. If a peer encounters a software crash or network timeout, the host application dynamically shifts into a non-blocking temporary acceptance worker, freezes the game update loops via thread-safe signaling, and re-syncs the complete visual and logic state array over a reliable TCP socket channel.

<p float="left">
  <img src="images/image-3.png" width="55%" alt="30 sec reconnection" />
  <img src="images/image-4.png" width="30%" alt="successful reconnection" />
</p>

---

### 2. Project File Structure & Directory Mapping

```text
├── app/
│   ├── BoardInteraction.cpp / .h  # Cell matrix hovering, bounding box logic, and cursor tracking
│   ├── GameReset.cpp / .h         # Full memory cleanup and runtime variable initialization rules
│   ├── LocalGameFlow.cpp / .h     # Main turn loop engine, phases, and triggers for local hotseat mode
│   ├── MenuFlow.cpp / .h          # Top-level window navigation handlers and binary game-save hooks
│   ├── NetworkGameFlow.cpp / .h   # Main multiplayer pipeline: matches shots, handles phases, and manages reconnects
│   └── StatusPanel.cpp / .h       # Graphic UI labels capturing network events, alerts, and descriptors
├── common/
│   ├── BattleTurn.h               # Thread-visible tracking enum representing current player turn rules
│   ├── BoardViewSnapshot.h        # View snapshot state mapping textures, cell enum status, and grids
│   ├── Coordinate.h               # Two-dimensional point structure containing row and column indices
│   ├── FleetLayout.h              # Unified fleet positioning array used across network serialization boundaries
│   ├── GameBoardSnapshot.h        # Logic state serialization blueprint for game recovery
│   ├── GameMode.h                 # Master menu control enum (Menu, Local, Network, HowToPlay)
│   ├── GamePhase.h                # Match flow tracker (Setup, WaitingForOpponent, Battle, Finished)
│   ├── PacketType.h               # Protocol byte header mapping for socket transaction validation
│   └── ShotResult.h               # State returns for targeting matrices (Miss, Hit, Sunk, Invalid)
├── core/
│   ├── GameBoard.cpp / .h         # Central calculation matrix; tracks active hit arrays, states, and ship logic vectors
│   └── GameText.cpp / .h          # Translates programmatic enum integers to readable alphanumeric strings
├── network/
│   ├── NetworkSetup.cpp / .h      # Multithreaded socket pools, UDP listeners, and async thread workers
└── main_folder/
    ├── Board.cpp / .h             # SFML-level graphical grid mapping, tile markers, and texture managers
    ├── Button.cpp / .h            # Event-driven interactive UI elements mapping relative screen pixel positions
    ├── Ship.cpp / .h              # Class for ship initialization and positioning
    └── main.cpp                   # App initialization entry point, main poll worker loop, and 60FPS tick governor
```

---

### 3. Concurrency and Multi-Thread Asynchronous Runtime
The project implements a decoupled, asynchronous multi-threaded system to guarantee real-time graphics execution while processing non-deterministic network I/O events in the background.

- **Thread Separation Architecture (`std::thread`):** To prevent network latency or blocking socket calls from introducing micro-stutters into the user interface, execution is split into isolated layers. The Main Thread remains unblocked to drive window polling events, update mouse tracking matrices, and flush visual assets to the screen at a stable 60FPS. Concurrently, a background Network Thread (`connectionThread`) is spawned to independently process LAN discovery protocols (`hostLogic` / `joinLogic`) and stream incoming peer datagrams via `receiveLoop`.

- **Lock-Free State Interfacing (`std::atomic`):** Shared variables checked by the main game loop but mutated by the background thread (such as `connected`, `opponentReady`, and `stopRequested`) are instantiated using `std::atomic` templates. These primitives are executed as indivisible hardware-level instructions by the CPU, avoiding the heavy scheduling penalties, context switching, and pipeline flushes associated with standard operating system locks.

- **Lock-Free Struct Packing (Register Optimization):** Frequent runtime communication packages, such as targeted coordinate positions (`IncomingShot`) and immediate firing responses (IncomingResult), are designed using compact memory footprints. By enforcing structural data sizes that align cleanly with standard machine word limits (using types like `int8_t`), the game loop extracts values via `getIncomingShot()` using single-cycle registry actions without incurring any mutex-locking contention.

- **Payload Memory Protection (`std::mutex` & `std::lock_guard`):** When a dropped client reconnects, massive state packages containing complete graphical canvas matrices (SyncStateData) must be safely transferred from the background thread to the primary loop. Because these vectors cannot be copied atomically, the system wraps critical write operations using a `std::mutex syncStateMutex`. The main thread reads this memory via RAII principles using `std::lock_guard`, which claims the lock and guarantees its release upon scope exit, preventing Deadlocks even if an exception occurs.

- **Asynchronous Status Messaging (Producer-Consumer Model):** Directly invoking graphics parameters or editing SFML objects (such as text boundaries) from a secondary execution thread causes driver exceptions and instant application failure. The system implements a thread-safe message queue where the background thread acts as a producer (`queueStatusMessage`) to push updates safely into a protected memory buffer. The main loop acts as the consumer (`getPendingStatusText`), extracting and displaying the logs safely within the unified rendering cycle.


![atomic flags](images/image-1.png)
---

### 4. Network Serialization and Protocol Mapping
Communication is managed through a customized, structured serialization layer built over SFML's low-level network constructs.

- **Network Sockets Allocation:** The network engine splits transport modes dynamically. It utilizes `sf::TcpSocket` for reliable, ordered delivery of high-stakes gameplay actions (shots, results, and structural synchronization states), while employing an ephemeral, non-blocking `sf::UdpSocket` bound to port `54000` to broadcast local area network discovery handshakes (`DISCOVER_BATTLESHIP_REQUEST`).

- **Byte Protocol Mapping (`PacketType`):** To enforce transaction integrity, every network transaction prepends a standard 32-bit signed integer acting as a protocol byte header mapping directly to a `PacketType` enum. This header is parsed first on receipt, allowing the `receiveLoop` to dynamically delegate the remaining buffer contents to the appropriate deserialization handler.

- **Real-Time Buffer Packaging:** Complex C++ standard library structures and game assets cannot cross socket barriers directly. The system features explicit serialization helpers (writeFleetLayout, writeBoardViewSnapshot) that decompose custom multi-dimensional data models into linear, packed binary packet streams (sf::Packet), which are reconstructed identically on the destination client via asymmetric reader functions (readBoardViewSnapshot).

![host logic](images/image-2.png)

---

### 5. External Frameworks & Build Requirements

**Compiler Requirements:** C++20 compliant compiler suite (GCC, MSVC, or Clang) utilizing native thread mapping engines.

**External Framework Dependencies:** SFML (Simple and Fast Multimedia Library). The system relies on the following modular framework bundles:

* `sfml-system:` Core timer mechanisms, ticks, threads, and internal string management.

- `sfml-window:` Operating system context mapping, window interactions, and event pooling.

- `sfml-graphics:` Render targets, shape transformations, custom text layouts, and coordinate transformations.

- `sfml-network:` TCP listener channels, sockets, and unified network data packing.

---

### 6. Graphical User Interface & Visual Synchronization Metrics

- **Dynamic Coordinate Mapping:** To ensure uniform input mapping across different desktop monitor boundaries, the interaction layer passes all mouse clicks through `window.mapPixelToCoords`. This translates absolute window pixel offsets into matching relative floating-point bounds inside our static 1000x600 coordinate view, preventing buttons and grids from becoming misaligned under multi-resolution or fullscreen settings.

- **Double Buffering:** The main render thread relies on SFML’s double-buffering architecture. Elements are composed and updated sequentially on an off-screen graphics pipeline context (`window.clear`) before being pushed forward simultaneously (`window.display`), which prevents rasterization frame artifacts or asset flickering from disturbing the visual field.

--- 

### 7. Group Contributions & Roles

The project work was mainly divided between two areas: local gameplay/UI implementation and multiplayer/game architecture.

The first team member - xyz - focused mainly on the **graphical client and local game interaction**. This included creating the SFML window, rendering the boards and buttons, implementing ship placement, random ship generation, drag-and-drop movement, rotation, hover effects and validation of correct placement on the board.

The second team member - Klaudia Gołubowska - focused mainly on the **game structure and multiplayer preparation**. This includes designing the shared game data structures, separating game logic from the graphical layer, planning the setup flow for two players, preparing the transition from ship placement to battle phase and designing the future client-server architecture for communication between two laptops.

When it comes to the **client-server architecture**, both team members contributed jointly to the development of the multiplayer features. This part of the project required constant collaboration, including discussing alternative solutions, testing different approaches, debugging connection and gameplay issues, and refining the overall flow of communication between the two game instances. As a result, the networking layer was shaped not as an isolated individual task, but as a shared effort combining implementation, problem-solving, and iterative improvement.
