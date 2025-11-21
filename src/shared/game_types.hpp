#pragma once

#include <cstddef>
#include <vector>
#include <utility>
#include <optional>

#include <nlohmann/json.hpp>

namespace BraendiDog {

  /**
   * @brief Card ranks for Brändi Dog.
   * TODO: Modify to include full card deck (i.e. all ranks)
   */
  enum class Rank{
    // Reduced deck ranks JACK, SEVEN, JOKER are omitted for first version
    // TODO: Add them back later
    ACE, KING, QUEEN, TEN, NINE, EIGHT, SIX, FIVE, FOUR, THREE, TWO
    // Full deck ranks
    // ACE, KING, QUEEN, JACK, TEN, NINE, EIGHT, SEVEN, SIX, FIVE, FOUR, THREE, TWO, JOKER
  };

  /**
   * @brief Card suits for Brändi Dog.
   */
  enum class Suit{
    HEARTS, DIAMONDS, CLUBS, SPADES
  };

  /**
   * @brief Possible board locations for a marble.
   */
  enum class BoardLocation {
    HOME,
    TRACK,
    FINISH
  };
 
  /**
   * @brief Different types of moves in Brändi Dog.
   */
  enum class MoveType {
    SIMPLE,
    SWAP,
    SEVEN,
    JOKER,
    START
  };
  
  /**
   * @brief Represents the position on the Brändi Dog board. 
   */
  struct Position {
    BoardLocation boardLocation; // Location on the board (HOME, TRACK, FINISH)
    size_t index; // Index on the track, finish area or home.
    size_t playerID; // Owner player index for marbles in HOME or FINISH areas
    
    // Constructors and Methods
    Position() = default;
    Position(BoardLocation loc, size_t idx, size_t pID);

    // Methods
    bool equals(const Position& other) const;
    bool isInHome() const;
    bool isInFinish() const;
  };

  /**
   * @brief Inline Serialization of Position to JSON.
   */
  inline void to_json(nlohmann::json& j, const Position& pos) {
    j["boardLocation"] = static_cast<int>(pos.boardLocation);
    j["index"] = pos.index;
    j["playerID"] = pos.playerID;
  };

  /**
   * @brief Inline Deserialization of Position from JSON.
   */
  inline void from_json(const nlohmann::json& j, Position& pos) {
    pos.boardLocation = static_cast<BoardLocation>(j.at("boardLocation").get<int>());
    pos.index = j.at("index").get<size_t>();
    pos.playerID = j.at("playerID").get<size_t>();
  };

  /**
   * @brief Represents a marble identifier for moves.
   */
  struct MarbleIdentifier { 
    size_t playerID;
    size_t marbleIdx;

    // Constructors and Methods
    MarbleIdentifier() = default;
    MarbleIdentifier(size_t pID, size_t mIdx);
  };

  /**
   * @brief Inline Serialization of MarbleIdentifier to JSON.
   */
  inline void to_json(nlohmann::json& j, const MarbleIdentifier& mid) {
    j["playerID"] = mid.playerID;
    j["marbleIdx"] = mid.marbleIdx;
  };

  /**
   * @brief Inline Deserialization of MarbleIdentifier from JSON.
   */
  inline void from_json(const nlohmann::json& j, MarbleIdentifier& mid) {
    mid.playerID = j.at("playerID").get<size_t>();
    mid.marbleIdx = j.at("marbleIdx").get<size_t>();
  };

  /**
   * @brief Represents one move including the card utilised, where said card lies in the player's hand, and what marbles get moved.  (includes affected marbles in case of swaps or sending home and actively moved marbles)
   */
  struct Move {
    size_t cardID;          // The card used for the move, referenced by it's index in the deck
    size_t handIndex;   // The index of the card in the player's hand
    std::vector<std::pair<MarbleIdentifier, Position>> movements; // The marbles being moved by this move and their target positions
    
    // Constructors and Methods
    Move() = default;
    Move(size_t cID, size_t hIndex, std::vector<std::pair<MarbleIdentifier, Position>> moves);
    
    // Getters
    size_t getCardID() const;
    size_t getHandIndex() const;
    const std::vector<std::pair<MarbleIdentifier, Position>>& getMovements() const;
  };

  /**
   * @brief Inline Serialization of Move to JSON.
   */
  inline void to_json(nlohmann::json& j, const Move& move) {
    j["cardID"] = move.cardID;
    j["handIndex"] = move.handIndex;
    j["movements"] = move.movements;
  };

  /**
   * @brief Inline Deserialization of Move from JSON.
   */
  inline void from_json(const nlohmann::json& j, Move& move) {
    move.cardID = j.at("cardID").get<size_t>();
    move.handIndex = j.at("handIndex").get<size_t>();
    move.movements = j.at("movements").get<std::vector<std::pair<MarbleIdentifier, Position>>>();
  };
}

namespace nlohmann {
  // Generic serialization for std::optional<T>
  template <typename T>
  struct adl_serializer<std::optional<T>> {
    static void to_json(json& j, const std::optional<T>& opt) {
      if (opt.has_value()) {
        j = *opt;  // Serialize the contained value
      } else {
        j = nullptr;  // Serialize as null
      }
    }

    static void from_json(const json& j, std::optional<T>& opt) {
      if (j.is_null()) {
        opt = std::nullopt;
      } else {
        opt = j.get<T>();  // Deserialize to the contained type
      }
    }
  };
}