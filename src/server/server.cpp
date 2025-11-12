#include "server/server.hpp"

#include <iostream>
#include <stdexcept>
#include <thread>

#include "shared/messages.hpp"

// Constructor: Initializes the server with the given port, player count, and
// computer player count
Server::Server(std::string serverAddress, int port) :
    serverAddress_(std::move(serverAddress)), port_(port), numberOfComputerPlayers_(0), numberOfRealPlayers_(0),
    acceptor_(sockpp::inet_address(serverAddress_, port_)) {
    if (!acceptor_) {
        throw std::runtime_error("Error creating the server: " + acceptor_.last_error_str());
    }
}

// Destructor: Automatically shuts down the server cleanly
Server::~Server() {
    stop(); // Ensure all connections are properly closed
}

// Starts the server and waits for players before running the game loop
void Server::start() {
    std::cout << "Server started, waiting for connections..." << std::endl;
    waitForPlayers();
}

void Server::stop() {
    running_ = false;
    acceptor_.shutdown(); // Prevent further connections

    // Close all client connections
    for (auto &[playerIndex, client]: clients_) {
        client->shutdown(); // Gracefully close the connection
    }
    clients_.clear(); // Remove all clients
}

void Server::waitForPlayers() {
    int playerCounter = 0;

    while (true) {
        sockpp::tcp_socket sock = acceptor_.accept();
        if (!sock) {
            throw std::runtime_error("Error accepting connection: " + acceptor_.last_error_str());
        }

        // Handle the new connection
        int playerIndex = handleNewConnection(std::move(sock), playerCounter);

        // Start a thread to process actions for this client
        std::thread(&Server::processPlayerActions, this, playerIndex).detach();

        // Handle post-connection workflow (e.g., broadcast updates, check
        // readiness)
        handlePostConnection(playerIndex);
    }
}

void Server::setNumberOfAIPlayers(int count) {
    std::cout << "setNumberOfAIPlayers called with count: " << count << std::endl << std::flush;
    numberOfComputerPlayers_ = count;
}

void Server::markPlayerReady(int playerId) { playerReadyStatus_[playerId] = true; }

bool Server::areAllPlayersReady() const {
    std::cout << "areAllPlayersReady Function called" << std::endl << std::flush;
    for (const auto &[playerId, isReady]: playerReadyStatus_) {
        std::cout << "playerId" << playerId << std::endl << std::flush;
        if (!isReady) {
            return false; // If any player is not ready, return false
        }
    }
    return true; // All players are ready
}

// Main game loop: Minimal placeholder version
void Server::run() {
    game_ = Game(numberOfComputerPlayers_ + numberOfRealPlayers_);
    game_.startGame();

    std::cout << "Game started on server (placeholder - no game logic yet)" << std::endl;
    game_.logGameState();

    // Send initial game state to all clients
    broadcastGameState();

    // TODO: Implement Brändi Dog game loop:
    // - Deal cards to players (send PRIV_CARDS_DEALT)
    // - Wait for player moves (REQ_PLAY_CARD messages)
    // - Validate moves according to Brändi Dog rules
    // - Update board state
    // - Broadcast BRDC_GAMESTATE_UPDATE after each move
    // - Check win conditions
    // - Send BRDC_RESULTS when game ends

    std::cout << "Game loop placeholder - waiting for Brändi Dog implementation" << std::endl;

    // For now, just keep server running
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

// Sends the current game state to all connected players
void Server::broadcastGameState() {
    const auto &current_game_state = game_.gameState;
    GameStateUpdateMessage gameStateMessage(current_game_state);

    for (auto &[playerIndex, client]: clients_) {
        try {
            client->write(gameStateMessage.toJson().dump() + "\n");
            std::cout << "Game state broadcasted to player " << playerIndex << std::endl;
        } catch (const std::exception &e) {
            std::cerr << "Error broadcasting to player " << playerIndex << ": " << e.what() << std::endl;
        }
    }
}

// Logs a player's action to the console
void Server::logPlayerAction(int playerIndex, const nlohmann::json &actionJson) {
    std::cout << "Player " << (playerIndex + 1) << " Action: " << actionJson.dump() << std::endl;
}

int Server::handleNewConnection(sockpp::tcp_socket sock, int &playerCounter) {
    int playerIndex = playerCounter++; // Assign unique player index
    clients_[playerIndex] = std::make_unique<sockpp::tcp_socket>(std::move(sock));

    // Send the player index to the client upon connection
    WelcomeMessage welcomeMessage(playerIndex);
    clients_[playerIndex]->write(welcomeMessage.toJson().dump() + "\n");
    std::cout << "Client " << playerIndex << " connected!" << std::endl;

    // Get player name from the client
    char buf[1024];
    ssize_t n = clients_[playerIndex]->read(buf, sizeof(buf));
    if (n <= 0) {
        throw std::runtime_error("Error reading player name: " + clients_[playerIndex]->last_error_str());
    }

    std::string receivedData(buf, n);
    nlohmann::json receivedJson = nlohmann::json::parse(receivedData);
    auto nameMessage = Message::fromJson(receivedJson);
    auto *setNameMessage = static_cast<SetNameMessage *>(nameMessage.get());
    std::string playerName = setNameMessage->name;
    std::cout << "Player " << playerIndex << " connected with name: " << playerName << std::endl;

    playerNames_.push_back(playerName); // Store the player's name
    playerReadyStatus_[playerIndex] = false; // Set as not ready initially
    numberOfRealPlayers_++; // Increment real player count

    std::cout << "Current number of real players: " << numberOfRealPlayers_ << std::endl;
    return playerIndex;
}

void Server::processPlayerActions(int playerIndex) {
    while (true) {
        try {
            char buf[1024];
            ssize_t n = clients_[playerIndex]->read(buf, sizeof(buf));
            if (n <= 0)
                break; // Connection closed or error

            std::string message(buf, n);
            nlohmann::json messageJson = nlohmann::json::parse(message);

            std::cout << "Received message from player " << playerIndex << ":\n " << message << std::endl << std::flush;

            auto parsedMessage = Message::fromJson(messageJson);
            MessageType messageType = parsedMessage->getMessageType();

            if (messageType == MessageType::SET_AI_PLAYERS) {
                auto *setAIMessage = static_cast<SetAIPlayersMessage *>(parsedMessage.get());
                int aiCount = setAIMessage->count;
                setNumberOfAIPlayers(aiCount);
                std::cout << "Number of Computer Players: " << aiCount << std::endl;

                // Broadcast update to all players
                AIPlayersUpdateMessage aiUpdateMessage(aiCount);
                for (auto &[index, client]: clients_) {
                    client->write(aiUpdateMessage.toJson().dump() + "\n");
                }
            } else if (messageType == MessageType::READY) {
                markPlayerReady((playerIndex));
                playerReadyStatus_[playerIndex] = true;
                std::cout << "Player " << playerIndex << " is ready!" << std::endl << std::flush;

                // Broadcast update of readiness to all players
                std::vector<PlayerInfo> players;
                for (size_t index = 0; index < playerNames_.size(); ++index) {
                    PlayerInfo playerInfo;
                    playerInfo.name = playerNames_[index];
                    playerInfo.ready = playerReadyStatus_[index];
                    players.push_back(playerInfo);
                }

                PlayerListUpdateMessage playerListMessage(players);
                for (const auto &[index, client]: clients_) {
                    client->write(playerListMessage.toJson().dump() + "\n");
                }
            } else if (messageType == MessageType::START_GAME) {
                if (areAllPlayersReady()) {
                    startGame();
                } else {
                    std::cerr << "Start Game request denied: Not all players are ready" << std::endl << std::flush;
                }
            }
            // TODO: Handle Brändi Dog game actions:
            // - REQ_PLAY_CARD: Validate and execute marble moves
            // - REQ_SKIP_TURN: Handle when player has no valid moves
            // - REQ_DISCONNECT: Handle player leaving

        } catch (const std::exception &ex) {
            std::cerr << "Error handling action from player " << playerIndex << ": " << ex.what() << std::endl;
            break;
        }
    }
}

void Server::handlePostConnection(int playerIndex) {
    // Transmit the updated player list to all clients
    std::vector<PlayerInfo> players;
    for (size_t index = 0; index < playerNames_.size(); ++index) {
        PlayerInfo playerInfo;
        playerInfo.name = playerNames_[index];
        playerInfo.ready = playerReadyStatus_[index];
        players.push_back(playerInfo);
    }

    PlayerListUpdateMessage playerListMessage(players);
    for (const auto &[index, client]: clients_) {
        client->write(playerListMessage.toJson().dump() + "\n");
    }
}

void Server::startGame() {
    GameStartNotificationMessage startGameMessage(numberOfComputerPlayers_, numberOfRealPlayers_);
    for (const auto &[playerIndex, client]: clients_) {
        client->write(startGameMessage.toJson().dump() + "\n");
    }
    std::cout << "All players are ready. Starting game..." << std::endl;
    run();
}
