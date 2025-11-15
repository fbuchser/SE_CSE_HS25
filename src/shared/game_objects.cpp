#include "shared/game_objects.hpp"
#include <nlohmann/json.hpp>

#include <cstddef>
#include <vector>
#include <utility>

namespace BraendiDog {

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

  // Player Methods

  // Player Constructor
  Player::Player(size_t playerID, const std::string& playerName)
      : id(playerID), name(playerName), startField(16 * playerID),
        startBlocked(std::nullopt),
        activeInRound(true),
        marbles{ 
          Position(BoardLocation::HOME, 0, playerID), 
          Position(BoardLocation::HOME, 1, playerID), 
          Position(BoardLocation::HOME, 2, playerID), 
          Position(BoardLocation::HOME, 3, playerID),
        },
        hand(std::vector<size_t>()) {}

  // Get Player ID
  size_t Player::getId() const {
    return id;
  }

  // Get Player Name
  std::string Player::getName() const {
    return name;
  }

  // Get Player Start Field
  size_t Player::getStartField() const {
    return startField;
  }

  std::optional<size_t> Player::getStartBlocked() const {
    return startBlocked;
  }

  // Get Player Start Blocked Status
  bool Player::isStartBlocked() const {
    return startBlocked.has_value();
  }

  // Check if Player is Active in Round
  bool Player::isActiveInRound() const {
    return activeInRound;
  }

  // Get Player Marbles
  const std::array<Position, 4>& Player::getMarbles() const {
    return marbles;
  }

  // Get Marble Position by Index
  const Position& Player::getMarblePosition(size_t marbleIndex) const {
    if (marbleIndex >= marbles.size()) {
      throw std::out_of_range("Marble index out of range");
    }
    return marbles[marbleIndex];
  }

  // Get Marble Index by Position
  std::optional<size_t> Player::getMarbleIndexByPos(const Position& pos) const {
    for (size_t i = 0; i < marbles.size(); ++i) {
      if (marbles[i].equals(pos)) {
        return i;
      }
    }
    return std::nullopt;
  }

  // Get Player Hand
  const std::vector<size_t>& Player::getHand() const {
    return hand;
  }

  // Set Marble Position by Index
  void Player::setMarblePosition(size_t marbleIndex, const Position& newPosition) {
    if (marbleIndex >= marbles.size()) {
      throw std::out_of_range("Marble index out of range");
    }
    marbles[marbleIndex] = newPosition;
  }
 
  // Set Player Active in Round
  void Player::setActiveInRound(bool isActive) {
    activeInRound = isActive;
  }

  // Set Player Start Blocked Status
  void Player::setStartBlocked(size_t blocked) {
    startBlocked = blocked;
  }

  // Reset Player Start Blocked Status
  void Player::resetStartBlocked() {
    startBlocked = std::nullopt;
  }

  // Set Player Hand
  void Player::setHand(const std::vector<size_t>& cardIds) {
    hand = cardIds;
  }

  // Pop Card From Hand
  size_t Player::popCardFromHand(size_t handIndex) {
    if (handIndex >= hand.size()) {
      throw std::out_of_range("Hand index out of range");
    }
    size_t cardId = hand[handIndex];
    hand.erase(hand.begin() + handIndex);
    return cardId;
  }

  // Check if Player has Finished
  bool Player::checkFinished() const {
    for (const auto& marble : marbles) {
      if (!marble.isInFinish()) {
        return false;
      }
    }
    return true;
  }

  // JSON Serialization
  nlohmann::json Player::toJson() const {
    nlohmann::json j;
    j["id"] = id;
    j["name"] = name;
    j["startBlocked"] = startBlocked.has_value() ? nlohmann::json(startBlocked.value()) : nlohmann::json(nullptr);
    j["marbles"] = nlohmann::json::array();
    for (const auto& marble : marbles) {
      j["marbles"].push_back(marble.toJson());
    }
    j["activeInRound"] = activeInRound;
    j["hand"] = hand;
    return j;
  }

  // JSON Deserialization
  Player Player::fromJson(const nlohmann::json& j) {
    size_t playerID = j["id"];
    std::string playerName = j["name"];
    Player player(playerID, playerName);
    if (!j["startBlocked"].is_null()) {
      player.startBlocked = j["startBlocked"].get<size_t>();
    }
    for (size_t i = 0; i < 4; ++i) {
      player.marbles[i] = Position::fromJson(j["marbles"][i]);
    }
    player.activeInRound = j["activeInRound"];
    player.hand = j["hand"].get<std::vector<size_t>>();
    return player;
  }
}