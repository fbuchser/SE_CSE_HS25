# LAMA Multiplayer Game - Architecture Overview

## Introduction
The LAMA Multiplayer Game is a client-server-based game implementation that allows multiple players (both human and AI) to participate in a turn-based card game. The system consists of a graphical user interface (GUI), a game logic module, a client module, and a server module. Communication between the client and the server is handled via TCP sockets, using JSON for data exchange.

## High-Level Architecture
The system follows a client-server architecture, where:
- The server manages the game state and enforces rules.
- The clients represent individual players, providing a GUI for user interaction and sending actions to the server.
- The game module encapsulates the game logic, handling actions such as drawing and playing cards.
- The GUI module provides the graphical interface using wxWidgets.

## Module Breakdown
### Client Module (client.cpp, client.hpp)
The `Client` class handles:
- Establishing a TCP connection to the server using `sockpp::tcp_connector`.
- Receiving the player index from the server.
- Listening for game state updates from the server in a separate thread.
- Sending game actions (`play`, `draw`, `exit`) as JSON messages.
- Registering a callback to update the GUI upon receiving messages.

Key Functions:
- `sendAction(nlohmann::json& actionJson)`: Sends an action to the server.
- `setUpdateCallback(std::function<void(const std::string&)>)`: Sets a callback for GUI updates.
- `getPlayerIndex()`: Retrieves the player's assigned index.
- `sendExit()`, `sendDraw()`, `sendPlay(int cardValue)`: Send specific game actions.

### Server Module (server.cpp, server.hpp)
The `Server` class manages the game and connected clients. It:
- Listens for incoming client connections using `sockpp::tcp_acceptor`.
- Assigns player indices and sends them to clients.
- Receives player actions and updates the game state.
- Simulates AI player actions.
- Broadcasts game state updates to all players.

Key Functions:
- `start()`: Initializes the server and waits for players.
- `waitForPlayers()`: Accepts connections and assigns player indices.
- `run()`: Main game loop handling player actions.
- `getNextMove(size_t currentPlayerIndex)`: Receives an action from a player.
- `broadcastGameState()`: Sends the updated game state to all players.
- `simulatePlayerAction(size_t playerIndex)`: AI player logic.

### GUI Module (gui.cpp, gui.hpp)
The GUI is built using wxWidgets and provides:
- A game window displaying the player's hand, opponent hands, and game status.
- Event-driven interactions for clicking the deck, playing cards, and exiting.
- A callback-based communication mechanism with the client.

Key Components:
- `LamaGame`: wxApp class initializing the GUI.
- `MainGameFrame`: Main game window that interacts with the `Client` and `Game` modules.
- Event handlers for deck clicks (`OnDeckClicked`), card clicks (`OnHandCardClicked`), and server updates (`OnServerUpdate`).
- `UpdateGamestate()`: Refreshes the GUI based on the latest game state.
- `UpdatePositions()`: Dynamically repositions UI elements.

### Game Logic Module (game.cpp, game.hpp)
The `Game` class encapsulates the game mechanics, including:
- Managing the deck, discard pile, and player hands.
- Validating player actions.
- Tracking the game state and determining the next player.
- Checking win conditions and calculating penalty points.
- Serializing and deserializing the game state for communication.

Key Functions:
- `playCard(size_t playerIndex, int cardValue)`: Handles playing a card.
- `drawCard(size_t playerIndex)`: Handles drawing a card.
- `exitRound(size_t playerIndex)`: Handles exiting the round.
- `serializeGameState()`, `deserializeGameState()`: Converts game state to/from JSON.
- `checkEndConditions()`, `whoHasWon()`: Determines game-over conditions.

## Communication Flow
1. Client connects to server -> Server assigns a player index.
2. Clients send actions (`play`, `draw`, `exit`) -> Server processes them.
3. Server updates game state -> Broadcasts the new state to clients.
4. Clients receive updates -> GUI refreshes to reflect changes.
5. Game continues until win conditions are met.

## Dependencies
- Networking: `sockpp` (TCP sockets)
- JSON Processing: `nlohmann/json.hpp`
- GUI: `wxWidgets`
- Multithreading: `std::thread` (for client-server communication)

## Future Improvements
- Implementing a matchmaking lobby.
- Enhancing AI decision-making.
- Adding reconnection support for disconnected clients.
- Adding more exhaustive and thorough tests.
