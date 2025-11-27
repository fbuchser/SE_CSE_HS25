#include "server/server.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "shared/game.hpp"
#include "shared/messages.hpp"

// ID Assignment order for new connections
const std::vector<int> Server::idAssignmentOrder{0, 2, 1, 3};

// Constructor: Initializes the server with the given address, port, and
// connection timeout limit
Server::Server(std::string serverAddress, int port, int connectionTimeout)
    : serverAddress_(std::move(serverAddress)),
      port_(port),
      connectionTimeout_(std::chrono::seconds(connectionTimeout)),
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

// Destructor
Server::~Server() {
  stop();  // Ensure all connections are properly closed
}

// Starts the server and waits for players before running the game loop
void Server::start() {
  if (!acceptor_.is_open()) {
    throw std::runtime_error("Error starting server: acceptor not running.");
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
    player.isActive = false;
    player.isReady = false;
  }
  numPlayers_ = 0;
  log("Server stopped.");
}

std::array<std::optional<std::string>, 4> Server::getPlayerNames() const {
    std::array<std::optional<std::string>, 4> names;
    for (int i = 0; i < 4; i++) {
      if (players_[i].isActive) {
        names[i] = players_[i].name;
      }
        
    }
    return names;
}

void Server::handlePlayCard(int playerId, const PlayCardRequestMessage& req) {
  // 0. Check if game is running
  if (!isGameRunning()) {
    PlayCardResponseMessage resp(false, "No game is running");
    return messagePlayer(playerId, resp.toJson());
  }

  // 1. Check if it's the current player's turn
  if (!game_->isMyTurn(playerId)) {
      PlayCardResponseMessage resp(false, "Not your turn");
      return messagePlayer(playerId, resp.toJson());
  }

  // try {
  // // 2. Validate move
  // // TODO: Game should have a validate move function instead
  // // auto legalMoves = game_->computeLegalMoves();
  // // auto it = std::find_if(legalMoves.begin(), legalMoves.end(),
  // //     [&](const BraendiDog::Move& m) { return m.matches(req); });

  // // if (it == legalMoves.end()) {
  // //     PlayCardResponseMessage resp(false, "Illegal move");
  // //     return messagePlayer(playerId, resp.toJson());
  // // }

  // // 3. Apply
  // // applyMoveToGame(*it);
  // } catch (ERR) {

  // }

  // 4. Respond to client
  PlayCardResponseMessage resp(true, "");
  messagePlayer(playerId, resp.toJson());

  // 5. Broadcast updated gamestate
  broadcastGameState();
}

void Server::handleRoundEnd() {
  log("Round ended (TODO: implement re-dealing and round logic).");
  // TODO: Fill in logic
}

void Server::handleGameEnd() {
  log("Game ended.");

  // Build a simple results message from leaderBoard
  const auto& leaderboard = game_->getLeaderBoard();

  GameResultsMessage resultsMsg(leaderboard);  // assuming such a ctor
  broadcastMessage(resultsMsg.toJson());

  // gameRunning_ = false;
  
  // TODO: Implement post game logic
  // For now, just stop server from running
  stop();
}

void Server::applyMoveToGame(const BraendiDog::Move& move) {
    // Remove card from player's hand
    game_->getPlayers()[game_->getCurrentPlayer()]
        ->removeCard(move.getHandIndex());

    // Apply each marble movement
    for (auto& [id, newPos] : move.getMovements()) {
        game_->getPlayers()[id.playerID]
            ->setMarblePosition(id.marbleIdx, newPos);
    }

    // If player finished:
    if (game_->players[current].value().hasFinished()) {
        game_->addLeaderBoardFinished(current);
        PlayerFinishedMessage msg(current);
        broadcastMessage(msg.toJson());
    }

    if (game_->checkGameEnd()) {
      handleGameEnd();
      return;
    }

    // Round/game end detection
    if (game_->checkRoundEnd()) {
      handleRoundEnd();
      return;
    }

    // Update current player
    game_->updateCurrentPlayer();
}

// Main game loop
// void Server::run() {
//   // Initialize game
//   game_ = std::makeBraendiDog::GameState(getPlayerNames());   // Implement buildGamePlayers()

//   log("Game started with " + std::to_string(numPlayers_) + " players");

//   // Send initial game state to all clients
//   broadcastGameState();

//   // TODO: Deal cards and send each player a CardsDealtMessage.
//   auto dealtCards = game_->dealCards();
//   for (auto& [id, hand] : dealtCards) {
//       CardsDealtMessage msg(id, hand);
//       messagePlayer(id, msg.toJson());
//   }

  // // For now, just keep server running
  // while (running_) {
    // Heartbeat and connection checking
    // If a player disconnects, broadcast PlayerDisconnectedMessage.
    // checkConnections();
    // std::this_thread::sleep_for(std::chrono::milliseconds(500));

    // TODO: Wait for a valid move or skip request from the current player
    // thread. Validate the move If valid → update state and broadcast a new
    // GameStateUpdateMessage. If invalid → respond with
    // PlayCardResponseMessage(success=false, err="Invalid move").

    // Detect if a player has finished → send PlayerFinishedMessage.
    // If game over → broadcast GameResultsMessage.
  // }

  // // TODO: Clean up
// }

int Server::getNumPlayers() const { return numPlayers_; }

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
    std::thread(&Server::handleNewMessage, this, playerId).detach();

    // Handle post-connection workflow (e.g., broadcast updates, check
    // readiness)
    // onSuccessfulConnection();
    broadcastPlayerList();
  }
}

int Server::handleNewConnection(sockpp::tcp_socket sock) {
  log("New connection request received");

  int playerId = -1;

  // Search for first non-occupied ID
  for (int id : idAssignmentOrder) {
    if (!players_[id].isActive) {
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

  log("Connecting player with ID " + std::to_string(playerId));

  ClientInfo& p = players_[playerId];
  p.id = playerId;
  p.socket = std::make_unique<sockpp::tcp_socket>(std::move(sock));
  p.isActive = true;
  p.isReady = false;
  p.lastHeartbeat = std::chrono::steady_clock::now();
  if (p.name.empty()) {
    p.name =
        "Player " + std::to_string(playerId);  // Default username for players
  }

  ++numPlayers_;

  // Send client its ID
  ConnectionResponseMessage welcomeMessage(true, "", playerId);
  messagePlayer(playerId, welcomeMessage.toJson());

  log("Player " + std::to_string(playerId) + " connected!");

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
  auto* setNameMessage =
      static_cast<ConnectionRequestMessage*>(nameMessage.get());
  const std::string playerName = setNameMessage->name;
  players_[playerId].name = playerName;

  log("Player " + std::to_string(playerId) +
      " connected with name: " + playerName);

  return playerId;
}

void Server::broadcastPlayerList() const {
  std::vector<PlayerInfo> playersInfo;

  for (const auto& p : players_) {
    if (!p.isActive) continue;

    PlayerInfo info;
    info.id = p.id;
    info.name = p.name;
    info.ready = p.isReady;
    playersInfo.push_back(info);
  }

  PlayerJoinedMessage playerJoinedMessage(playersInfo);
  broadcastMessage(playerJoinedMessage.toJson());
}

void Server::handleNewMessage(int playerId) {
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

      log("Parsed message from player " + std::to_string(playerId) + ":\n " +
          parsedMessage->toString());

      if (messageType == MessageType::REQ_READY) {
        setPlayerReady((playerId));
        broadcastPlayerList();

      } else if (messageType == MessageType::REQ_START_GAME) {
        log("Player " + std::to_string(playerId) + " requested to start game");

        if (playerId != 0) {
          logError(
              "Start Game request denied: Only the first player can request to "
              "start game.");
        } else if (areAllPlayersReady() && numPlayers_ >= 2) {
          startGame();
        } else {
          logError("Start Game request denied: Not all players are ready");
        }
      } else if (messageType == MessageType::REQ_PLAY_CARD) {
        log("Player " + std::to_string(playerId) +
            " requested to player a card");

        auto* msg = static_cast<PlayCardRequestMessage*>(parsedMessage.get());
        handlePlayCard(playerId, *msg);
      } else if (messageType == MessageType::REQ_SKIP_TURN) {
        log("Player " + std::to_string(playerId) +
            " requested to skip their turn");

      } else if (messageType == MessageType::REQ_DISCONNECT) {
        log("Player " + std::to_string(playerId) + " requested to disconnect");
      }

    } catch (const std::exception& ex) {
      logError("Error handling action from player " + std::to_string(playerId) +
               ": " + ex.what());
      break;
    }
  }
}

void Server::onSuccessfulConnection() {
  broadcastPlayerList();
  // // Build and broadcast updated player list.
  // std::vector<PlayerInfo> playersInfo;

  // for (const auto& p : players_) {
  //   if (!p.isActive) continue;

  //   PlayerInfo info;
  //   info.name = p.name;
  //   info.ready = p.isReady;
  //   playersInfo.push_back(info);
  // }

  // PlayerJoinedMessage msg(playersInfo);
  // broadcastMessage(msg.toJson());
}

void Server::setPlayerReady(int playerId) {
  log("setPlayerReady Function called by " + std::to_string(playerId));

  if (playerId < 0 || playerId >= 4) {
    return;
  }

  auto& p = players_[playerId];
  if (!p.isActive) return;  // Check if player is active

  players_[playerId].isReady = true;
  log("Player " + std::to_string(playerId) + " is ready!");
}

bool Server::areAllPlayersReady() const {
  log("areAllPlayersReady Function called.");

  int numReady = 0;

  for (const auto& player : players_) {
    if (!player.isActive){
      continue;
    }

    if (!player.isReady) {
      log("Player " + std::to_string(player.id) + " is not ready");
      return false;  // If any player is not ready, return false
    }
    numReady++;
  }
  return (numReady >= 2);  // At least 2 players are ready
}

void Server::checkConnections() {
  using namespace std::chrono;

  const auto now = steady_clock::now();

  for (auto& player : players_) {
    // Not connected, continue
    if (!player.isActive || !player.socket) continue;

    if (player.lastHeartbeat.time_since_epoch().count() == 0) continue;

    if (now - player.lastHeartbeat > connectionTimeout_) {
      log("Player " + std::to_string(player.id) + " timed out.");
      player.socket->shutdown();
      player.socket->close();
      player.isActive = false;
      player.isReady = false;

      if (numPlayers_ > 0) {
        --numPlayers_;
      }
      // onSuccessfulConnection();

      broadcastPlayerList();
    }
  }
}

void Server::messagePlayer(int playerId, const nlohmann::json& message) const {
  if (playerId < 0 || playerId >= 4) {
    log("Sending message to invalid player ID.");
    return;
  }

  auto& p = players_[playerId];
  if (!p.isActive || !p.socket) {
    log("Sending message to inactive player.");
    return;
  }

  try {
    std::string data = message.dump() + "\n";
    p.socket->write(data);

    log("Sending message to " + std::to_string(playerId) + ": " + data);
  } catch (const std::exception& e) {
    logError("Failed to send message to player " + std::to_string(playerId) +
             ": " + e.what());
  }
}

void Server::broadcastMessage(const nlohmann::json& message) const {
  for (auto& p : players_) {
    if (p.isActive) {
      messagePlayer(p.id, message);
    }
  }
}

void Server::broadcastGameState() const {
  log("Broadcasting game state");

  GameStateUpdateMessage msg(*game_);
  broadcastMessage(msg.toJson());
}

void Server::startGame() {
  log("All players ready, starting game...");

  // Build list of players for GameState
  auto gamePlayers = getPlayerNames();

  // Initialize Game
  game_ = std::make_unique<BraendiDog::GameState>(gamePlayers);
  running_ = true;

  // Notify clients game is starting
  GameStartMessage startMsg(numPlayers_);
  broadcastMessage(startMsg.toJson());

  // Deal cards and send to each active player
  auto dealtCards = game_->dealCards();

  for (const auto& [id, hand] : dealtCards) {
    CardsDealtMessage cardsMsg(id, hand);
    messagePlayer(static_cast<int>(id), cardsMsg.toJson());
  }

  // Broadcast initial game state
  broadcastGameState();

  // If you want, you can still keep run() but it’s not necessary for basic turn-based
  // run();
}

// void Server::startGame() {
//   log("All players ready, starting game...");

//   GameStartMessage msg(numPlayers_);
//   broadcastMessage(msg.toJson());

//   run();
// }

void Server::log(const std::string& message) const {
  std::cout << "[Server] " << message << std::endl;
}

void Server::logError(const std::string& message) const {
  std::cout << "[ERROR] " << message << std::endl << std::flush;

  std::cerr << "[ERROR] " << message << std::endl << std::flush;
}

// Logs a player's action to the console
void Server::logPlayerAction(int playerId,
                             const nlohmann::json& actionJson) const {
  std::cout << "[Action] Player " << playerId << ": " << actionJson.dump()
            << std::endl;
}
