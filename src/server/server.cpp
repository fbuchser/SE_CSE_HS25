#include "server/server.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "shared/messages.hpp"

// Constructor: Initializes the server with the given port, player count, and
// computer player count
Server::Server(std::string serverAddress, int port, int connectionTimeout)
    : serverAddress_(std::move(serverAddress)),
      port_(port),
      connectionTimeout_(connectionTimeout),
      acceptor_() {
  if (!acceptor_.open(sockpp::inet_address(port_))) {
    throw std::runtime_error("Error creating the server: " +
                             acceptor_.last_error_str());
  }

  // Initialize players (inactive)
  for (int i = 0; i < 4; ++i) {
    players_[i].id = i;
  }
}

// Destructor: Automatically shuts down the server cleanly
Server::~Server() {
  stop();  // Ensure all connections are properly closed
}

// Starts the server and waits for players before running the game loop
void Server::start() {
  if (!acceptor_.is_open()) {
    throw std::runtime_error("Failed to start server: acceptor not running.");
  }

  log("Server listening on " + serverAddress_ + ":" + std::to_string(port_) +
      ", waiting for players...");

  waitForPlayers();
}

void Server::stop() {
  if (!running_) {
    return;
  }

  running_ = false;
  acceptor_.shutdown();  // Prevent further connections

  // Close all client connections
  for (auto& player : players_) {
    // Gracefully close the connection
    player.socket->shutdown();
    player.socket->close();
    player.active = false;
    player.isReady = false;
  }
  numPlayers_ = 0;
  log("Server stopped.");
}

// Main game loop: Minimal placeholder version
void Server::run() {
  game_ = Game(numPlayers_);
  game_.startGame();

  log("Game started with " + std::to_string(numPlayers_) + " players");
  game_.logGameState();

  // Send initial game state to all clients
  broadcastGameState();

  std::cout << "Game loop placeholder - waiting for Brändi Dog implementation"
            << std::endl;

  // For now, just keep server running
  while (running_) {
    checkConnections();
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
  }
}

void Server::waitForPlayers() {
  int playerCounter = 0;

  while (true) {
    log("Waiting for players to connect");

    sockpp::tcp_socket sock = acceptor_.accept();
    if (!sock) {
      throw std::runtime_error("Error accepting connection: " +
                               acceptor_.last_error_str());
    }

    // Handle the new connection
    int playerId = handleNewConnection(std::move(sock));
    if (playerId < 0) {
      continue;  // Game is full, connection rejected.
    }

    // Start a thread to process actions for this client
    std::thread(&Server::processPlayerActions, this, playerId).detach();

    // Handle post-connection workflow (e.g., broadcast updates, check
    // readiness)
    handlePostConnection();
  }
}

int Server::handleNewConnection(sockpp::tcp_socket sock) {
  log("New connection request received");

  static const int idAssignmentOrder[4] = {0, 2, 1, 3};

  int playerId = -1;
  for (int id : idAssignmentOrder) {
    if (!players_[id].active) {
      playerId = id;
      break;
    }
  }

  if (playerId == -1) {
    sock.shutdown();
    sock.close();
    log("Connection error: maximum players reached.");
    return -1;
  }

  log("Connection player with ID " + std::to_string(playerId));

  PlayerSlot& p = players_[playerId];
  p.id = playerId;
  p.socket = std::make_unique<sockpp::tcp_socket>(std::move(sock));
  p.active = true;
  p.isReady = false;
  p.lastHeartbeat = std::chrono::steady_clock::now();
  if (p.name.empty()) {
    p.name =
        "Player " + std::to_string(playerId);  // Default username for players
  }

  ++numPlayers_;
  log("Client assigned to slot/ID " + std::to_string(playerId));

  // Send client its ID
  WelcomeMessage welcomeMessage(playerId);
  sendMessageToPlayer(playerId, welcomeMessage.toJson());

  log("Client " + std::to_string(playerId) + " connected!");

  // Get player name from the client
  char buf[1024];
  ssize_t n = players_[playerId].socket->read(buf, sizeof(buf));
  if (n <= 0) {
    throw std::runtime_error("Error reading player name: " +
                             players_[playerId].socket->last_error_str());
  }

  std::string receivedData(buf, n);
  nlohmann::json receivedJson = nlohmann::json::parse(receivedData);
  auto nameMessage = Message::fromJson(receivedJson);
  auto* setNameMessage = static_cast<SetNameMessage*>(nameMessage.get());
  std::string playerName = setNameMessage->name;
  players_[playerId].name = playerName;

  log("Player " + std::to_string(playerId) +
      " connected with name: " + playerName);

  return playerId;
}

int Server::getNumPlayers() const { return numPlayers_; }

void Server::processPlayerActions(int playerId) {
  while (true) {
    try {
      char buf[1024];
      ssize_t n = players_[playerId].socket->read(buf, sizeof(buf));
      if (n <= 0) break;  // Connection closed or error

      std::string message(buf, n);
      nlohmann::json messageJson = nlohmann::json::parse(message);

      log("Received message from player " + std::to_string(playerId) + ":\n " +
          message);

      auto parsedMessage = Message::fromJson(messageJson);
      MessageType messageType = parsedMessage->getMessageType();

      if (messageType == MessageType::READY) {
        markPlayerReady((playerId));
        players_[playerId].isReady = true;
        log("Player " + std::to_string(playerId) + " is ready!");

        // Broadcast update of readiness to all players
        std::vector<PlayerInfo> playersInfo;

        for (const auto& p : players_) {
          if (!p.active) continue;

          PlayerInfo info;
          info.name = p.name;
          info.ready = p.isReady;
          playersInfo.push_back(info);
        }

        PlayerListUpdateMessage playerListMessage(playersInfo);
        broadcastMessage(playerListMessage.toJson());
      } else if (messageType == MessageType::START_GAME) {
        if (areAllPlayersReady()) {
          startGame();
        } else {
          std::cerr << "Start Game request denied: Not all players are ready"
                    << std::endl
                    << std::flush;
        }
      }
      // TODO Sophie: Handle other possible actions here...

    } catch (const std::exception& ex) {
      std::cerr << "Error handling action from player " << playerId << ": "
                << ex.what() << std::endl;
      break;
    }
  }
}

void Server::handlePostConnection() {
  // Build and broadcast updated player list.
  std::vector<PlayerInfo> playersInfo;

  for (const auto& p : players_) {
    if (!p.active) continue;

    PlayerInfo info;
    info.name = p.name;
    info.ready = p.isReady;
    playersInfo.push_back(info);
  }

  PlayerListUpdateMessage msg(playersInfo);
  broadcastMessage(msg.toJson());
}

void Server::markPlayerReady(int playerId) {
  log("markPlayerReady Function called by " + std::to_string(playerId));

  if (playerId < 0 || playerId >= 4) {
    return;
  }

  auto& p = players_[playerId];
  if (!p.active) return;  // Check if player is active

  players_[playerId].isReady = true;
  log("Player " + std::to_string(playerId) + " is now ready.");
}

bool Server::areAllPlayersReady() const {
  log("areAllPlayersReady Function called.");
  for (const auto& player : players_) {
    std::cout << "playerId" << index << std::endl << std::flush;
    if (!player.isReady) {
      return false;  // If any player is not ready, return false
    }
  }
  return true;  // All players are ready
}

void Server::checkConnections() {
  using namespace std::chrono;

  const auto now = steady_clock::now();
  const auto timeout = seconds(30);  // Example.

  for (auto& player : players_) {
    // Not connected, continue
    if (!player.active || !player.socket) continue;

    if (player.lastHeartbeat.time_since_epoch().count() == 0) continue;

    if (now - player.lastHeartbeat > timeout) {
      log("Player " + std::to_string(player.id) + " timed out.");
      player.socket->shutdown();
      player.socket->close();
      player.active = false;
      player.isReady = false;

      if (numPlayers_ > 0) {
        --numPlayers_;
      }
      handlePostConnection();
    }
  }
}

void Server::sendMessageToPlayer(int playerId, const nlohmann::json& message) {
  if (playerId < 0 || playerId >= 4) {
    log("Sending message to invalid player ID.");
    return;
  }

  auto& p = players_[playerId];
  if (!p.active || !p.socket) {
    return;
  }

  try {
    std::string data = message.dump() + "\n";
    p.socket->write(data);
  } catch (const std::exception& e) {
    log("Failed to send to player " + std::to_string(playerId) + ": " +
        e.what());
  }
}

void Server::broadcastMessage(const nlohmann::json& message) {
  for (auto& p : players_) {
    if (p.active) {
      sendMessageToPlayer(p.id, message);
    }
  }
}

void Server::broadcastGameState() {
  GameStateUpdateMessage msg(game_.gameState);
  broadcastMessage(msg.toJson());
}

void Server::startGame() {
  log("All players ready, starting game...");
  GameStartNotificationMessage startGameMessage(numPlayers_);
  broadcastMessage(startGameMessage.toJson());
  run();
}

void Server::log(const std::string& message) const {
  std::cout << "[Server] " << message << std::endl;
}

// Logs a player's action to the console
void Server::logPlayerAction(int playerId, const nlohmann::json& actionJson) {
  std::cout << "[Action] Player " << playerId << ": " << actionJson.dump()
            << std::endl;
}
