#include "shared/game.hpp"

#include <iostream>
#include <nlohmann/json.hpp>


namespace BraendiDog {

  // Constructor
  GameState::GameState(const std::array<std::optional<std::string>, 4>& gamePlayers) {
    currentPlayer = 0; // First player to start always player 0
    roundStartPlayer = 0; // First player to start always player 0
    roundCardCount = 6; // Initial card count per player -> Round 1 = 6 cards
    lastPlayedCard = std::nullopt;
    leaderBoard.fill(4); // Initialize with invalid player IDs

    // Initialise players
    players.fill(std::nullopt);
    for (size_t i = 0; i < gamePlayers.size(); ++i) {
      if (gamePlayers[i].has_value()) {
        players[i] = Player(i, gamePlayers[i].value());
      }
    }

    // Initialise deck
    deck = std::array<Card, 52>(); // TODO: Fix card deck implementation and adjust size if necessary
  };


  //// Getters ////

  //Get deck
  const std::array<Card, 52>& GameState::getDeck() const { //TODO: Adjust deck size for Implementation
    return deck;
  }

  //Get players
  const std::array<std::optional<Player>, 4>& GameState::getPlayers() const {
    return players;
  }
  
  //Get current player index
  size_t GameState::getCurrentPlayer() const {
    return currentPlayer;
  }

  //Get round start player index
  size_t GameState::getRoundStartPlayer() const {
    return roundStartPlayer;
  }

  //Get round card count
  size_t GameState::getRoundCardCount() const {
    return roundCardCount;
  }

  //Get last played card
  std::optional<size_t> GameState::getLastPlayedCard() const {
    return lastPlayedCard;
  }

  //Get leaderboard
  const std::array<size_t, 4>& GameState::getLeaderBoard() const {
    return leaderBoard;
  }


  //// Setters ////

  // Set current player index
  void GameState::setCurrentPlayer(size_t playerIndex) {
    currentPlayer = playerIndex;
  }

  // Set round start player index
  void GameState::updateRoundStartPlayer() {
    // Implementation: Set to next player in sequence
    // with activeInGame implemented check player status and set to next non null, active player in array
  }

  // Set round card count
  void GameState::updateRoundCardCount() {
    if (roundCardCount > 2) {
      roundCardCount--;
    }
    else {
      roundCardCount = 6; // Reset to 6 after reaching minimum of 2
    }
  }

  // Set last played card
  void GameState::setLastPlayedCard(std::optional<size_t> cardID) {
    lastPlayedCard = cardID;
  }

  // Add player to leaderboard as finished
  void GameState::addLeaderBoardFinished(size_t playerID) {
    for (size_t i = 0; i < leaderBoard.size(); ++i) {
      if (leaderBoard[i] == 4) { // Find first empty slot from start
        leaderBoard[i] = playerID;
        break;
      }
    }
  }

  // Add player to leaderboard as disconnected
  void GameState::addLeaderBoardDisconnected(size_t playerID) {
    for (size_t i = 0; i < leaderBoard.size(); ++i) {
      size_t revIndex = leaderBoard.size() - 1 - i;
      if (leaderBoard[revIndex] == 4) { // Find first empty slot from end
        leaderBoard[revIndex] = playerID;
        break;
      }
    }
  }

}


// // Constructor definitions
// Game::Game() = default;

// Game::Game(int numberOfPlayers) { initializeGame(numberOfPlayers); }

// // Game setup
// void Game::initializeGame(int numberOfPlayers) {
//   gameState.players.clear();
//   gameState.players.reserve(numberOfPlayers);

//   for (int i = 0; i < numberOfPlayers; ++i) {
//     DummyPlayer player;
//     player.name = "Player " + std::to_string(i + 1);
//     player.isActive = true;
//     gameState.players.push_back(player);
//   }

//   gameState.currentPlayer = 0;
//   gameState.gameStarted = false;

//   std::cout << "Game initialized with " << numberOfPlayers << " players"
//             << std::endl;
// }

// void Game::startGame() {
//   if (gameState.players.empty()) {
//     throw std::runtime_error("No players in the game to start.");
//   }

//   gameState.gameStarted = true;
//   gameState.currentPlayer = 0;
  
//   std::cout << "Game started with " << gameState.players.size() << " players" << std::endl;
  
// }

// // Utility functions
// std::string Game::getPlayerName(size_t playerIndex) const {
//   if (playerIndex >= gameState.players.size()) {
//     return "Unknown Player";
//   }
//   return gameState.players.at(playerIndex).name;
// }

// size_t Game::getPlayerSize() const { return gameState.players.size(); }

// size_t Game::getCurrentPlayerIndex() const { return gameState.currentPlayer; }

// bool Game::checkEndConditions() const {
//   // TODO: Implement Brändi Dog end conditions:
//   // - Check if any player has all marbles in finish
//   // - Check if only one player remains active
//   return false;
// }

// std::string Game::whoHasWon() const {
//   // TODO: Implement Brändi Dog winner determination
//   // For now, return empty string
//   return "";
// }

// // Debugging and I/O
// void Game::logGameState() const {
//   std::cout << "---- Game State ----\n"
//             << "Game Started: " << (gameState.gameStarted ? "Yes" : "No")
//             << '\n'
//             << "Current Player: " << (gameState.currentPlayer + 1) << '\n'
//             << "Number of Players: " << gameState.players.size() << '\n';

//   for (size_t i = 0; i < gameState.players.size(); ++i) {
//     const auto& player = gameState.players[i];
//     std::cout << "  Player " << (i + 1) << ": " << player.name
//               << " (Active: " << (player.isActive ? "Yes" : "No") << ")\n";
//   }

//   std::cout << "---------------------\n";
// }

// std::string Game::serializeGameState() const {
//   return nlohmann::json(gameState).dump();
// }

// void Game::deserializeGameState(const std::string& serializedState) {
//   try {
//     auto jsonState = nlohmann::json::parse(serializedState);

//     // Basic validation
//     if (!jsonState.contains("players") || !jsonState["players"].is_array()) {
//       throw std::runtime_error(
//           "Invalid game state: Missing or malformed 'players'.");
//     }

//     // Deserialize
//     gameState = jsonState.get<GameState>();

//     std::cout << "Game state deserialized successfully" << std::endl;
//   } catch (const nlohmann::json::exception& e) {
//     std::cerr << "JSON deserialization error: " << e.what() << std::endl;
//     throw std::runtime_error(std::string("JSON deserialization error: ") +
//                              e.what());
//   } catch (const std::runtime_error& e) {
//     std::cerr << "Game state validation error: " << e.what() << std::endl;
//     throw;
//   }
// }