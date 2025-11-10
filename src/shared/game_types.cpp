#include "shared/game_types.hpp"

#include <iostream>
#include <nlohmann/json.hpp>

#include <cstddef>


namespace BraendiDog {

  // Position Methods

  // Position Constructor
  Position::Position(BoardLocation loc, size_t idx, size_t pID)
      : boardLocation(loc), index(idx), playerID(pID) {}

  // Position Equality Check
  bool Position::equals(const Position& other) const {
    return (boardLocation == other.boardLocation) && (index == other.index) && ((playerID == other.playerID) || (boardLocation == BoardLocation::TRACK));
  }

  // Position to JSON
  nlohmann::json Position::toJson() const {
    nlohmann::json j;
    j["boardLocation"] = static_cast<int>(boardLocation);
    j["index"] = index;
    j["playerID"] = playerID;
    return j;
  }

  // Position from JSON
  Position Position::fromJson(const nlohmann::json& j) {
    BoardLocation loc = static_cast<BoardLocation>(j.at("boardLocation").get<int>());
    size_t idx = j.at("index").get<size_t>();
    size_t pID = j.at("playerID").get<size_t>();
    return Position(loc, idx, pID);
  }

  // Move Methods
  
  // Move Constructor
  Move::Move(size_t cID, size_t hIndex, std::vector<std::pair<Marble*, Position>> moves)
      : cardID(cID), handIndex(hIndex), movements(std::move(moves)) {}
  
  // Move to JSON
  nlohmann::json Move::toJson() const {
    nlohmann::json j;
    j["cardID"] = cardID;
    j["handIndex"] = handIndex;
    j["movements"] = nlohmann::json::array();
    for (const auto& move : movements) {
      nlohmann::json moveJson;
      //TODO: Implement Marble toJson method
    }
    return j;
  }

  // Move from JSON
  Move Move::fromJson(const nlohmann::json& j) {
    size_t cID = j.at("cardID").get<size_t>();
    size_t hIndex = j.at("handIndex").get<size_t>();
    std::vector<std::pair<Marble*, Position>> moves;
    for (const auto& moveJson : j.at("movements")) {
      // TODO: Implement Marble fromJson method
    }
    return Move(cID, hIndex, std::move(moves));
  }

}