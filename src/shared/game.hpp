#pragma once

#include <nlohmann/json.hpp>
#include "shared/game_types.hpp"
#include "shared/game_objects.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace BraendiDog {

  /**
  * @brief GameState implementation.
  * @param deck Full deck of cards.
  * @param players List of players in the game.
  * @param currentPlayer Index of the current player.
  * @param roundStartPlayer Index of the player who started the current round.
  * @param roundCardCount Number of cards dealt in the current round.
  * @param lastPlayedCard ID of the last played card.
  * @param leaderBoard Ordered list of player IDs based on their finishing position.
  */
  class GameState {
    private:
      std::array<Card, 52> deck;                       ///< Full deck of cards. //TODO: Adjust deck size for Implementation
      std::array<std::optional<Player>, 4> players;    ///< List of players in the game.
      size_t currentPlayer;                            ///< Index of the current player.
      size_t roundStartPlayer;                         ///< Index of the player who started the current round.
      size_t roundCardCount;                           ///< Number of cards dealt in the current round.
      std::optional<size_t> lastPlayedCard;            ///< ID of the last played card.
      std::array<size_t, 4> leaderBoard;               ///< Player IDs in finishing order.
    
    public:
      // Constructors
      GameState() = default;
      GameState(const std::array<std::optional<std::string>, 4>& gamePlayers); // takes player names in array representing 4 players and IDs as indices
      
      // Friend declaration for JSON serialization
      friend void to_json(nlohmann::json& j, const GameState& gs);
      friend void from_json(const nlohmann::json& j, GameState& gs);

      // Getters
      const std::array<Card, 52>& getDeck() const; //TODO: Adjust deck size for Implementation
      const std::array<std::optional<Player>, 4>& getPlayers() const;
      size_t getCurrentPlayer() const;
      size_t getRoundStartPlayer() const;
      size_t getRoundCardCount() const;
      std::optional<size_t> getLastPlayedCard() const;
      const std::array<size_t, 4>& getLeaderBoard() const;

      // Setters
      void setCurrentPlayer(size_t playerIndex);
      void updateRoundStartPlayer();
      void updateRoundCardCount();
      void setLastPlayedCard(std::optional<size_t> cardID);
      void addLeaderBoardFinished(size_t playerID);
      void addLeaderBoardDisconnected(size_t playerID);

      // Methods

      // TODO: Implement game logic methods

  };

  // Inline Serialization of GameState to JSON.
  inline void to_json(nlohmann::json& j, const GameState& gs) {
    j["deck"] = gs.getDeck();
    j["players"] = gs.getPlayers();
    j["currentPlayer"] = gs.getCurrentPlayer();
    j["roundStartPlayer"] = gs.getRoundStartPlayer();
    j["roundCardCount"] = gs.getRoundCardCount();
    j["lastPlayedCard"] = gs.getLastPlayedCard();
    j["leaderBoard"] = gs.getLeaderBoard();
  };

  // Inline Deserialization of GameState from JSON.
  inline void from_json(const nlohmann::json& j, GameState& gs) {
    gs.deck = j.at("deck").get<std::array<Card, 52>>();
    gs.players = j.at("players").get<std::array<std::optional<Player>, 4>>();
    gs.currentPlayer = j.at("currentPlayer").get<size_t>();
    gs.roundStartPlayer = j.at("roundStartPlayer").get<size_t>();
    gs.roundCardCount = j.at("roundCardCount").get<size_t>();
    gs.lastPlayedCard = j.at("lastPlayedCard").get<std::optional<size_t>>();
    gs.leaderBoard = j.at("leaderBoard").get<std::array<size_t, 4>>();
  }; 

} // namespace BraendiDog