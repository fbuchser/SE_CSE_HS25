#pragma once
#include "game_types.hpp"
#include <nlohmann/json.hpp>

#include <cstddef>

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
  
  
}