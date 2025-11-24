#pragma once

#include <cstddef>
#include <nlohmann/json.hpp>
#include <utility>
#include <vector>

#include "shared/game_types.hpp"

namespace BraendiDog {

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
  Card() = default;
  Card(Rank r, Suit s);

  // Getters
  Rank getRank() const;
  Suit getSuit() const;
  const std::vector<std::pair<MoveType, int>>& getMoveRules() const;

  // Operator Overloads (Needed for testing)
  bool operator==(const Card& other) const {
    return rank == other.rank && suit == other.suit;
  }
  bool operator!=(const Card& other) const {
    return !(*this == other);
  }

  // Friend declaration for JSON serialization
  friend void to_json(nlohmann::json& j, const Card& card);
  friend void from_json(const nlohmann::json& j, Card& card);
};

/**
 * @brief Inline Serialization of Card to JSON.
 */
inline void to_json(nlohmann::json& j, const Card& card) {
  j["rank"] = static_cast<int>(card.getRank());
  j["suit"] = static_cast<int>(card.getSuit());
  j["moveRules"] = nlohmann::json::array();
  for (const auto& rule : card.getMoveRules()) {
    nlohmann::json ruleJson;
    ruleJson["type"] = static_cast<int>(rule.first);
    ruleJson["value"] = rule.second;
    j["moveRules"].push_back(ruleJson);
  }
};

/**
 * @brief Inline Deserialization of Card from JSON.
 */
inline void from_json(const nlohmann::json& j, Card& card) {
  card.rank = static_cast<Rank>(j.at("rank").get<int>());
  card.suit = static_cast<Suit>(j.at("suit").get<int>());
  card.moveRules.clear();
  for (const auto& ruleJson : j.at("moveRules")) {
    card.moveRules.emplace_back(
        static_cast<MoveType>(ruleJson.at("type").get<int>()),
        ruleJson.at("value").get<int>());
  };
};

/**
 * @brief Player object.
 */
class Player {
 private:
  // Constant attributes - no longer const due to deserialization implementation
  size_t id;          // player ID
  std::string name;   // chosen username
  size_t startField;  // starting field on the board -> 16*playerID

  // Status attributes
  std::optional<size_t> startBlocked;  // is starting field blocked
  bool activeInRound;                  // is player active in the current round
  bool activeInGame;                   // is player active in the current game

  // Game attributes
  std::array<Position, 4> marbles;  // player's marbles
  std::vector<size_t> hand;         // cards currently in player's hand

 public:
  // Constructors and Methods
  Player() = default;
  Player(size_t pID, const std::string& pName);

  // Getters
  size_t getId() const;
  std::string getName() const;
  size_t getStartField() const;
  std::optional<size_t> getStartBlocked() const;
  bool isStartBlocked() const;
  bool isActiveInRound() const;
  bool isActiveInGame() const;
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

  // Methods
  size_t popCardFromHand(size_t handIndex);
  bool checkFinished() const;

  // Friend declaration for JSON serialization
  friend void to_json(nlohmann::json& j, const Player& player);
  friend void from_json(const nlohmann::json& j, Player& player);
};

/**
 * @brief Inline Serialization of Player to JSON.
 */
inline void to_json(nlohmann::json& j, const Player& player) {
  j["id"] = player.getId();
  j["name"] = player.getName();
  j["startField"] = player.getStartField();
  j["startBlocked"] = player.getStartBlocked().has_value()
                          ? nlohmann::json(player.getStartBlocked().value())
                          : nlohmann::json(nullptr);
  j["marbles"] = player.getMarbles();
  j["activeInRound"] = player.isActiveInRound();
  j["activeInGame"] = player.isActiveInGame();
  j["hand"] = player.getHand();
};

/**
 * @brief Inline Deserialization of Player from JSON.
 */
inline void from_json(const nlohmann::json& j, Player& player) {
  player.id = j.at("id").get<size_t>();
  player.name = j.at("name").get<std::string>();
  player.startField = j.at("startField").get<size_t>();
  if (j.at("startBlocked").is_null()) {
    player.startBlocked = std::nullopt;
  } else {
    player.startBlocked = j.at("startBlocked").get<size_t>();
  }
  player.marbles = j.at("marbles").get<std::array<Position, 4>>();
  player.activeInRound = j.at("activeInRound").get<bool>();
  player.activeInGame = j.at("activeInGame").get<bool>();
  player.hand = j.at("hand").get<std::vector<size_t>>();
};
}  // namespace BraendiDog