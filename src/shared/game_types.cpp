#include "shared/game_types.hpp"

#include <iostream>
#include <nlohmann/json.hpp>

#include <cstddef>


namespace BraendiDog {

  // Position Methods

  // Position Constructor
  Position::Position(BoardLocation loc, size_t idx, size_t pID)
      : boardLocation(loc), index(idx), playerID(pID) {
        if (pID > 3 || (loc!=BoardLocation::TRACK && idx > 3) || (loc==BoardLocation::TRACK && idx > 63)) {
          throw std::out_of_range("Invalid Board Position");
        }
      }

  // Position Equality Check
  bool Position::equals(const Position& other) const {
    return (boardLocation == other.boardLocation) && (index == other.index) && ((playerID == other.playerID) || (boardLocation == BoardLocation::TRACK));
  }

  // isInHome Method
  bool Position::isInHome() const {
    return boardLocation == BoardLocation::HOME;
  } 

  // isInFinish Method
  bool Position::isInFinish() const {
    return boardLocation == BoardLocation::FINISH;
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

  // MarbleIdentifier
  MarbleIdentifier::MarbleIdentifier(size_t pID, size_t mIdx)
      : playerID(pID), marbleIdx(mIdx) {
        if (pID > 3 || mIdx > 3) {
          throw std::out_of_range("Invalid marble identifier");
        }
      }
  
  // MarbleIdentifier to JSON
  nlohmann::json MarbleIdentifier::toJson() const {
    nlohmann::json j;
    j["playerID"] = playerID;
    j["marbleIdx"] = marbleIdx;
    return j;
  }

  // MarbleIdentifier from JSON
  MarbleIdentifier MarbleIdentifier::fromJson(const nlohmann::json& j) {
    size_t pID = j.at("playerID").get<size_t>();
    size_t mIdx = j.at("marbleIdx").get<size_t>();
    return MarbleIdentifier(pID, mIdx);
  }

  // Move Methods
  
  // Move Constructor
  Move::Move(size_t cID, size_t hIndex, std::vector<std::pair<MarbleIdentifier, Position>> moves)
      : cardID(cID), handIndex(hIndex), movements(moves) {
        if (cID > 52) { // TODO: adjust decksize here // Currently assuming a standard deck size
          throw std::out_of_range("Invalid card index");
        }
      }
  
  // Get Card ID
  size_t Move::getCardID() const {
    return cardID;
  }

  // Get Hand Index
  size_t Move::getHandIndex() const {
    return handIndex;
  }

  // Get Movements
  const std::vector<std::pair<MarbleIdentifier, Position>>& Move::getMovements() const {
    return movements;
  }

  // Move to JSON
  nlohmann::json Move::toJson() const {
    nlohmann::json j;
    j["cardID"] = cardID;
    j["handIndex"] = handIndex;
    j["movements"] = nlohmann::json::array();
    for (const auto& move : movements) {
      nlohmann::json moveJson;
      moveJson["marbleIdentifier"] = move.first.toJson();
      moveJson["position"] = move.second.toJson();
      j["movements"].push_back(moveJson);
    }
    return j;
  }

  // Move from JSON
  Move Move::fromJson(const nlohmann::json& j) {
    size_t cID = j.at("cardID").get<size_t>();
    size_t hIndex = j.at("handIndex").get<size_t>();
    std::vector<std::pair<MarbleIdentifier, Position>> moves;
    for (const auto& moveJson : j.at("movements")) {
      MarbleIdentifier mID = MarbleIdentifier::fromJson(moveJson.at("marbleIdentifier"));
      Position pos = Position::fromJson(moveJson.at("position"));
      moves.emplace_back(mID, pos);
    }
    return Move(cID, hIndex, moves);
  }

}