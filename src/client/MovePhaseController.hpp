#pragma once

#include <functional>
#include <optional>
#include <vector>

#include "client/client.hpp"
#include "shared/game_types.hpp"

class MovePhaseController {
 public:
  explicit MovePhaseController(Client* client, size_t myPlayerIndex);

  // Update incoming state from server / UI (call when gamestate updates)
  void setPlayerHand(const std::vector<size_t>& hand);
  void setPlayerMarbles(const std::vector<std::vector<int>>& marbles);
  void setMyTurn(bool myTurn);

  // UI actions (call when the user clicks)
  void onCardClicked(int handIndex);
  void onBoardPositionClicked(const BraendiDog::Position& pos);
  void onBoardSpotClicked(
      int spotIndex);  // convenience wrapper for track spots

  // helpers / getters
  int getSelectedHandIndex() const;
  std::optional<BraendiDog::MarbleIdentifier> getSelectedMarble() const;

  // callbacks UI can attach to for visual feedback
  // statusCallback: message for statusText
  std::function<void(const std::string&)> statusCallback;
  // selectionChangedCallback: redraw/highlight the UI when selection changes
  std::function<void()> selectionChangedCallback;

 private:
  Client* client_ = nullptr;
  size_t myPlayerIndex_ = 0;

  bool myTurn_ = false;       // whether it's this client's turn
  std::vector<size_t> hand_;  // the player's current hand (card IDs)

  int selectedHandIndex_ = -1;  // -1 none
  size_t selectedCardID_ = 0;
  std::optional<BraendiDog::MarbleIdentifier> selectedMarble_;

  // board mapping: playerID -> 4 marbles -> spot index (or -1 if not on track)
  std::vector<std::vector<int>> playerMarbles_;

  void clearSelection();
};