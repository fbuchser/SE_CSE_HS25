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

  // Update incoming state from server / UI (call when gamestate updates)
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
  BraendiDog::GameState& gameState_;

  bool myTurn_ = false;  // whether it's this client's turn

  int selectedHandIndex_ = -1;  // -1 none
  size_t selectedCardID_ = 0;
  std::optional<BraendiDog::MarbleIdentifier> selectedMarble_;

  void clearSelection();
};