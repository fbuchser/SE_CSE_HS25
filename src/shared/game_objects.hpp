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


} // namespace BraendiDog