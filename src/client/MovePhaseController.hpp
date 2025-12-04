#pragma once

#include <functional>
#include <optional>
#include <vector>

#include "client/client.hpp"
#include "shared/game.hpp"
#include "shared/game_types.hpp"

class MovePhaseController {
 public:
  explicit MovePhaseController(Client* client, size_t myPlayerIndex,
                               BraendiDog::GameState& gameState);

  // UI actions (call when the user clicks)
  /**
   * @brief Handle the event when a card in the player's hand is clicked.
   * @param handIndex The index of the clicked card in the player's hand.
   */
  void onCardClicked(int handIndex);
  /**
   * @brief Handle the event when a board position is clicked.
   * @param pos The position on the board that was clicked.
   */
  void onBoardPositionClicked(const BraendiDog::Position& pos);
  /**
   * @brief Handle the event when a board spot is clicked (convenience wrapper
   * for track spots).
   * @param spotIndex The index of the spot on the track.
   */
  void onBoardSpotClicked(
      int spotIndex);  // convenience wrapper for track spots

  // helpers / getters
  /**
   * @brief Get the index of the currently selected card in hand.
   * @return The index of the selected card, or -1 if no card is selected.
   */
  int getSelectedHandIndex() const;
  /**
   * @brief Get the currently selected marble identifier.
   * @return An optional containing the selected marble identifier, or
   * std::nullopt if none is selected.
   */
  std::optional<BraendiDog::MarbleIdentifier> getSelectedMarble() const;

  // Setter for legal moves
  /**
   * @brief Set the legal moves available for the current turn.
   * @param moves A vector of legal moves.
   */
  void setLegalMoves(const std::vector<BraendiDog::Move> moves);

  // Filtering of legal moves based on selection
  /**
   * @brief Filter the legal moves based on the current selection - Card only.
   */
  void filterByCard(int handIndex);
  /**
   * @brief Filter the legal moves based on the current selection - Marble only.
   */
  void filterByMarble(const BraendiDog::MarbleIdentifier& marbleId);
  /**
   * @brief Find a matching move for a given destination position.
   * @param dest The destination position to find a matching move for.
   * @return An optional containing the matching move, or std::nullopt if none
   * found.
   */
  std::optional<BraendiDog::Move> findMatchingMove(
      const BraendiDog::Position& dest) const;

  // callbacks UI can attach to for visual feedback
  /**
   * @brief Callback function to update the status message in the UI.
   * @param s The status message to display.
   */
  std::function<void(const std::string&)> statusCallback;
  /**
   * @brief Callback function to notify when the selection has changed.
   */
  std::function<void()> selectionChangedCallback;

 private:
  Client* client_;        ///< Pointer to the client for sending messages
  size_t myPlayerIndex_;  ///< Index of the local player
  BraendiDog::GameState& gameState_;  ///< Reference to the current game state

  // Legal Options
  std::vector<BraendiDog::Move> legalMoves_;     ///< Cached legal moves for the
                                                 ///< current turn
  std::vector<BraendiDog::Move> filteredMoves_;  ///< Filtered moves based on
                                                 ///< selection

  // Selection state
  int selectedHandIndex_;  ///< Index of the selected card in hand, -1 if none
  int selectedCardID_;     ///< ID of the selected card
  std::optional<BraendiDog::MarbleIdentifier>
      selectedMarble_;  ///< Selected marble

  /**
   * @brief Clear the current selections (card and marble).
   */
  void clearSelection();
};