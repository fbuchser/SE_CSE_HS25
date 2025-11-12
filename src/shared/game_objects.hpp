#pragma once
#include "shared/game_types.hpp"
#include <nlohmann/json.hpp>

#include <cstddef>
#include <vector>
#include <utility>

namespace BraendiDog {

  /**
   * @brief Marble objects.
   */
  class Marble {
    private:
      Position position;
      size_t playerID;
      // size_t id; // marble ID within player's marbles (0-3) // TODO: Implement if needed

    public:
      // Constructors and Methods
      Marble(Position pos, size_t pID);
        
      Position getPosition() const;
      void setPosition(Position pos);
      size_t getPlayerID() const;
      bool isInHome() const;
      bool isInFinish() const;
        
      // JSON serialization
      nlohmann::json toJson() const;
      static Marble fromJson(const nlohmann::json& j);
  };

  /**
   * @brief Card objects.
   */
  class Card {
    private:
      Rank rank;
      Suit suit;
      std::vector<std::pair<MoveType, int>> moveRules;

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
      size_t id; // player ID
      std::string name; // chosen username
      size_t startField; // starting field on the board -> 16*playerID
      std::array<Marble, 4> marbles; // player's marbles
      bool activeInRound; // is player active in the current round
      std::vector<size_t> hand; // cards currently in player's hand
      // bool activeInGame; // TODO: Implement if needed
    
    public:
      // Constructors and Methods
      Player(size_t pID, const std::string& pName); 

      // Getters
      size_t getId() const;
      std::string getName() const;
      size_t getStartField() const;
      std::array<Marble, 4> getMarbles() const;
      std::vector<size_t> getHand() const;
      bool isActiveInRound() const;

      // Setters
      void setHand(const std::vector<size_t>& cardIds);
      void setActiveInRound(bool isActive);

      // JSON serialization
      nlohmann::json toJson() const;
      static Player fromJson(const nlohmann::json& j);
  };

} // namespace BraendiDog