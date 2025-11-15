#pragma once

#include <cstddef>
#include <vector>
#include <utility>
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
    Position(BoardLocation loc, size_t idx, size_t pID);

    bool equals(const Position& other) const;
    bool isInHome() const;
    bool isInFinish() const;

    nlohmann::json toJson() const;
    static Position fromJson(const nlohmann::json& j);
  };

  /**
   * @brief Represents a marble identifier for moves.
   */
  
  struct MarbleIdentifier { 
    size_t playerID;
    size_t marbleIdx;

    MarbleIdentifier(size_t pID, size_t mIdx);

    // Add these:
    nlohmann::json toJson() const;
    static MarbleIdentifier fromJson(const nlohmann::json& j);
  };
  

  /**
   * @brief Represents one move including the card utilised, where said card lies in the player's hand, and what marbles get moved.  (includes affected marbles in case of swaps or sending home and actively moved marbles)
   */
  struct Move {
    size_t cardID;          // The card used for the move, referenced by it's index in the deck
    size_t handIndex;   // The index of the card in the player's hand
    std::vector<std::pair<MarbleIdentifier, Position>> movements; // The marbles being moved by this move and their target positions
    
    // Constructors and Methods
    Move(size_t cID, size_t hIndex, std::vector<std::pair<MarbleIdentifier, Position>> moves);
    
    // Getters
    size_t getCardID() const;
    size_t getHandIndex() const;
    const std::vector<std::pair<MarbleIdentifier, Position>>& getMovements() const;

    nlohmann::json toJson() const;
    static Move fromJson(const nlohmann::json& j);
  };
}