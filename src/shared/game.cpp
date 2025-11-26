#include "shared/game.hpp"

#include <algorithm>  // for std::shuffle, std::sort
#include <cstdlib>
#include <iostream>
#include <nlohmann/json.hpp>
#include <numeric>  // for std::iota
#include <random>   // for std::random_device, std::mt19937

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
      deck[cardIdx++] = Card(static_cast<Rank>(r), static_cast<Suit>(s));
    }
  }

  // Add 2 Jokers
  deck[cardIdx++] = Card(Rank::JOKER, Suit::JOKER);
  deck[cardIdx++] = Card(Rank::JOKER, Suit::JOKER);
};

//// Getters ////

// Get deck
const std::array<Card, 54>& GameState::getDeck() const { return deck; }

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

// Set current player index to next active in round
void GameState::updateCurrentPlayer() {
  // Go to next player in players array with activeInRound true
  size_t nextPlayer = (currentPlayer + 1) % players.size();
  while (true) {
    if (players[nextPlayer].has_value() &&
        players[nextPlayer]->isActiveInRound()) {
      currentPlayer = nextPlayer;
      break;
    }
    nextPlayer = (nextPlayer + 1) % players.size();
  }
}

// Set round start player index
void GameState::updateRoundStartPlayer() {
  // Go to next player in players array with activeInGame true
  size_t nextPlayer = (roundStartPlayer + 1) % players.size();
  while (true) {
    if (players[nextPlayer].has_value() &&
        players[nextPlayer]->isActiveInGame()) {
      roundStartPlayer = nextPlayer;
      break;
    }
    nextPlayer = (nextPlayer + 1) % players.size();
  }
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

// Is it the turn of the specified player
bool GameState::isMyTurn(size_t playerIndex) const {
  return currentPlayer == playerIndex;
}

// Get count of active players in round
size_t GameState::getActiveInRoundCount() const {
  size_t count = 0;
  for (const auto& playerOpt : players) {
    if (playerOpt.has_value() && playerOpt->isActiveInRound()) {
      count++;
    }
  }
  return count;
}

// Get count of active players in game
size_t GameState::getActiveInGameCount() const {
  size_t count = 0;
  for (const auto& playerOpt : players) {
    if (playerOpt.has_value() && playerOpt->isActiveInGame()) {
      count++;
    }
  }
  return count;
}

// Check if the current round has ended
bool GameState::checkRoundEnd() const {
  return getActiveInRoundCount() == 0;  // All players have played their cards
}

// Check if the game has ended
bool GameState::checkGameEnd() const {
  return getActiveInGameCount() <= 1;  // Only one or no active players left
}

// Get indices of active players in game
std::vector<size_t> GameState::getActivePlayerIndices() const {
  std::vector<size_t> activeIndices = std::vector<size_t>();
  for (size_t i = 0; i < players.size(); ++i) {
    if (players[i].has_value() && players[i]->isActiveInGame()) {
      activeIndices.push_back(i);
    }
  }
  return activeIndices;
}

// Deal cards to players
std::map<size_t, std::vector<size_t>> GameState::dealCards() const {
  std::map<size_t, std::vector<size_t>> dealtCards;
  // Collect active players
  std::vector<size_t> activePlayers = getActivePlayerIndices();

  // Create random number generator
  static std::random_device rd;
  static std::mt19937 gen(rd());

  // Create a shuffled deck of card indices
  std::vector<size_t> cardIndices(deck.size());
  std::iota(cardIndices.begin(), cardIndices.end(), 0);
  std::shuffle(cardIndices.begin(), cardIndices.end(), gen);

  // Deal first N cards
  size_t cardIdx = 0;
  for (size_t playerID : activePlayers) {
    dealtCards[playerID] =
        std::vector<size_t>(cardIndices.begin() + cardIdx,
                            cardIndices.begin() + cardIdx + roundCardCount);
    cardIdx += roundCardCount;
  }

  // After dealing cards to each player, sort their hand
  for (size_t playerID : activePlayers) {
    std::sort(dealtCards[playerID].begin(), dealtCards[playerID].end(),
              [](size_t a, size_t b) {
                // Jokers (52, 53) sort to the end
                if (a >= 52 && b >= 52)
                  return a < b;             // Both jokers, keep order
                if (a >= 52) return false;  // a is joker, b comes first
                if (b >= 52) return true;   // b is joker, a comes first

                // Regular cards: sort by rank (idx % 13)
                int rankA = a % 13, rankB = b % 13;
                if (rankA != rankB) return rankA < rankB;
                return a < b;  // Same rank, sort by suit (a/13)
              });
  }

  return dealtCards;
}

}  // namespace BraendiDog
