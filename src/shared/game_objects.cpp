#include "shared/game_objects.hpp"
#include <nlohmann/json.hpp>

#include <cstddef>

namespace BraendiDog {

  // Marble Methods

  // Marble Constructor
  Marble::Marble(Position pos, size_t pID)
      : position(pos), playerID(pID) {}

  // Get Marble Position
  Position Marble::getPosition() const {
    return position;
  }

  // Get Marble Player ID
  size_t Marble::getPlayerID() const {
    return playerID;
  }

  // Set Marble Position
  void Marble::setPosition(Position pos) {
    position = pos;
  }

  // isInHome Method
  bool Marble::isInHome() const {
    return position.boardLocation == BoardLocation::HOME;
  } 
  // isInFinish Method
  bool Marble::isInFinish() const {
    return position.boardLocation == BoardLocation::FINISH;
  }

  // JSON Serialization
  nlohmann::json Marble::toJson() const {
    nlohmann::json j;
    j["position"] = position.toJson();
    j["playerID"] = playerID;
    return j;
  }

  // JSON Deserialization
  Marble Marble::fromJson(const nlohmann::json& j) {
    Position pos = Position::fromJson(j["position"]);
    size_t pID = j["playerID"];
    return Marble(pos, pID);
  }

}