#pragma once
#include "shared/game_types.hpp"
#include <nlohmann/json.hpp>

#include <cstddef>
#include <vector>
#include <utility>

namespace BraendiDog {

  /**
   * @brief Card objects.
   */
  class Card {
    private:
      const Rank rank;
      const Suit suit;
      const std::vector<std::pair<MoveType, int>> moveRules;

    public:
      // Constructors and Methods
      Card(Rank r, Suit s, std::vector<std::pair<MoveType, int>> rules);
        
      Rank getRank() const;
      Suit getSuit() const;
      const std::vector<std::pair<MoveType, int>>& getMoveRules() const;
        
      // JSON serialization
      nlohmann::json toJson() const;
      static Card fromJson(const nlohmann::json& j);  
  };

  /**
   * @brief Player object.
   */
  class Player {
    private:
      // Constant attributes
      const size_t id; // player ID
      const std::string name; // chosen username
      const size_t startField; // starting field on the board -> 16*playerID
      
      // Status attributes
      std::optional<size_t> startBlocked; // is starting field blocked
      bool activeInRound; // is player active in the current round
      // bool activeInGame; // TODO: Implement if needed

      // Game attributes
      std::array<Position, 4> marbles; // player's marbles
      std::vector<size_t> hand; // cards currently in player's hand
      
    
    public:
      // Constructors and Methods
      Player(size_t pID, const std::string& pName); 

      // Getters
      size_t getId() const;
      std::string getName() const;
      size_t getStartField() const;
      std::optional<size_t> getStartBlocked() const;
      bool isStartBlocked() const;
      bool isActiveInRound() const;
      const std::array<Position, 4>& getMarbles() const;
      const Position& getMarblePosition(size_t marbleIndex) const;
      std::optional<size_t> getMarbleIndexByPos(const Position& pos) const;
      const std::vector<size_t>& getHand() const;


      // Setters
      void setMarblePosition(size_t marbleIndex, const Position& newPosition);
      void setHand(const std::vector<size_t>& cardIds);
      void setStartBlocked(size_t blocked);
      void resetStartBlocked();
      void setActiveInRound(bool isActive);

      // Function
      size_t popCardFromHand(size_t handIndex);
      bool checkFinished() const;

      // JSON serialization
      nlohmann::json toJson() const;
      static Player fromJson(const nlohmann::json& j);
  };

} // namespace BraendiDog