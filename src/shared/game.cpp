#include "shared/game.hpp"

#include <iostream>
#include <nlohmann/json.hpp>

namespace BraendiDog {

// Constructor
GameState::GameState(
    const std::array<std::optional<std::string>, 4>& gamePlayers) {
  currentPlayer = 0;     // First player to start always player 0
  roundStartPlayer = 0;  // First player to start always player 0
  roundCardCount = 6;    // Initial card count per player -> Round 1 = 6 cards
  lastPlayedCard = std::nullopt;
  leaderBoard.fill(4);  // Initialize with invalid player IDs

  // Initialise players
  players.fill(std::nullopt);
  for (size_t i = 0; i < gamePlayers.size(); ++i) {
    if (gamePlayers[i].has_value()) {
      players[i] = Player(i, gamePlayers[i].value());
    }
  }

  // Initialise deck
  deck = std::array<Card, 54>();
  size_t cardIdx = 0;
  // Ace, 2, ..., King (Clubs, Diamonds, Hearts, Spades) + 2 Jokers
  for (size_t s = 0; s < 4; ++s) {
    for (size_t r = 0; r < 13; ++r) {
      cardIdx = r + (s*13);
      deck[cardIdx] = Card(static_cast<Rank>(r), static_cast<Suit>(s));
    }
  }

  // Add 2 Jokers
  deck[cardIdx++] = Card(Rank::JOKER, Suit::JOKER);
  deck[cardIdx++] = Card(Rank::JOKER, Suit::JOKER);
};

//// Getters ////

// Get deck
const std::array<Card, 54>& GameState::getDeck()
    const {
  return deck;
}

// Get players
const std::array<std::optional<Player>, 4>& GameState::getPlayers() const {
  return players;
}

// Get current player index
size_t GameState::getCurrentPlayer() const { return currentPlayer; }

// Get round start player index
size_t GameState::getRoundStartPlayer() const { return roundStartPlayer; }

// Get round card count
size_t GameState::getRoundCardCount() const { return roundCardCount; }

// Get last played card
std::optional<size_t> GameState::getLastPlayedCard() const {
  return lastPlayedCard;
}

// Get leaderboard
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
  // with activeInGame implemented check player status and set to next non null,
  // active player in array
}

// Set round card count
void GameState::updateRoundCardCount() {
  if (roundCardCount > 2) {
    roundCardCount--;
  } else {
    roundCardCount = 6;  // Reset to 6 after reaching minimum of 2
  }
}

// Set last played card
void GameState::setLastPlayedCard(std::optional<size_t> cardID) {
  lastPlayedCard = cardID;
}

// Add player to leaderboard as finished
void GameState::addLeaderBoardFinished(size_t playerID) {
  for (size_t i = 0; i < leaderBoard.size(); ++i) {
    if (leaderBoard[i] == 4) {  // Find first empty slot from start
      leaderBoard[i] = playerID;
      break;
    }
  }
}

// Add player to leaderboard as disconnected
void GameState::addLeaderBoardDisconnected(size_t playerID) {
  for (size_t i = 0; i < leaderBoard.size(); ++i) {
    size_t revIndex = leaderBoard.size() - 1 - i;
    if (leaderBoard[revIndex] == 4) {  // Find first empty slot from end
      leaderBoard[revIndex] = playerID;
      break;
    }
  }
}

/// Methods ///

// Deal cards to players
std::map<size_t, std::vector<size_t>> GameState::dealCards() const {
  std::map<size_t, std::vector<size_t>> dealtCards;
  // Implementation: Deal cards from deck to players
  
  return dealtCards;
}

}  // namespace BraendiDog
