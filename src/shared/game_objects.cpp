#include "shared/game_objects.hpp"
#include <nlohmann/json.hpp>

#include <cstddef>
#include <vector>
#include <utility>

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

  // Card Methods

  // Card Constructor
  Card::Card(Rank r, Suit s, std::vector<std::pair<MoveType, int>> rules)
      : rank(r), suit(s), moveRules(rules) {}
  
  // Get Card Rank
  Rank Card::getRank() const {
    return rank;
  }

  // Get Card Suit
  Suit Card::getSuit() const {
    return suit;
  }

  // Get Card Move Rules
  const std::vector<std::pair<MoveType, int>>& Card::getMoveRules() const {
    return moveRules;
  }

  // JSON Serialization
  nlohmann::json Card::toJson() const {
    nlohmann::json j;
    j["rank"] = static_cast<int>(rank);
    j["suit"] = static_cast<int>(suit);
    j["moveRules"] = nlohmann::json::array();
    for (const auto& rule : moveRules) {
      nlohmann::json ruleJson;
      ruleJson["type"] = static_cast<int>(rule.first);
      ruleJson["value"] = rule.second;
      j["moveRules"].push_back(ruleJson);
    } 
    return j;
  }

  // JSON Deserialization
  Card Card::fromJson(const nlohmann::json& j) {
    Rank r = static_cast<Rank>(j["rank"].get<int>());
    Suit s = static_cast<Suit>(j["suit"].get<int>());
    std::vector<std::pair<MoveType, int>> rules;
    for (const auto& ruleJson : j["moveRules"]) {
      MoveType type = static_cast<MoveType>(ruleJson["type"].get<int>());
      int value = ruleJson["value"];
      rules.emplace_back(type, value);
    }
    return Card(r, s, rules);
  }

}