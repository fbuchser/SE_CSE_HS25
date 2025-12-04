#include "client/MovePhaseController.hpp"

#include <iostream>
#include <stdexcept>

MovePhaseController::MovePhaseController(Client* client, size_t myPlayerIndex,
                                         BraendiDog::GameState& gameState)
    : client_(client), myPlayerIndex_(myPlayerIndex), gameState_(gameState) {}

void MovePhaseController::setMyTurn(bool myTurn) {
  myTurn_ = myTurn;
  if (statusCallback) {
    statusCallback(myTurn_ ? "It's your turn — pick a card."
                           : "Waiting for other players...");
  }
  // When turn changes, clear selection to avoid stale state
  if (!myTurn_) clearSelection();
  if (selectionChangedCallback) selectionChangedCallback();
}

void MovePhaseController::onCardClicked(int handIndex) {
  if (!myTurn_) {
    if (statusCallback) statusCallback("It's not your turn.");
    return;
  }

  if (handIndex < 0 ||
      handIndex >= static_cast<int>(gameState_.getPlayers()[myPlayerIndex_]
                                        .value()
                                        .getHand()
                                        .size())) {
    if (statusCallback) statusCallback("Invalid card selection.");
    return;
  }

  // Select the card, reset selected marble
  selectedHandIndex_ = handIndex;
  selectedCardID_ =
      gameState_.getPlayers()[myPlayerIndex_].value().getHand()[handIndex];
  selectedMarble_.reset();
  if (statusCallback) {
    statusCallback("Card selected (ID=" + std::to_string(selectedCardID_) +
                   "). Select one of your marbles to move.");
  }
  if (selectionChangedCallback) selectionChangedCallback();
}
void MovePhaseController::onBoardPositionClicked(
    const BraendiDog::Position& pos) {
  if (!myTurn_) {
    if (statusCallback) statusCallback("It's not your turn.");
    return;
  }

  // === CASE 1: No card selected ===
  if (selectedHandIndex_ == -1) {
    // Try selecting one of your marbles
    auto marbleId = gameState_.isFieldOccupied(pos);

    if (marbleId.has_value() && marbleId->playerID == myPlayerIndex_) {
      selectedMarble_ = marbleId.value();
      if (statusCallback)
        statusCallback(
            "Marble selected. Now select a destination with a card.");
      if (selectionChangedCallback) selectionChangedCallback();
      return;
    }

    // No card + clicked not your marble
    if (statusCallback)
      statusCallback("Click one of your marbles to select it.");
    return;
  }

  // === CASE 2: Card selected but no marble selected ===
  if (!selectedMarble_.has_value()) {
    if (pos.boardLocation == BraendiDog::BoardLocation::TRACK &&
        pos.playerID == myPlayerIndex_) {
      // find marble
      const auto& myMarbles =
          gameState_.getPlayers()[myPlayerIndex_].value().getMarbles();
      for (size_t m = 0; m < myMarbles.size(); ++m) {
        if (myMarbles[m].boardLocation == BraendiDog::BoardLocation::TRACK &&
            myMarbles[m].index == pos.index) {
          selectedMarble_ = BraendiDog::MarbleIdentifier(myPlayerIndex_, m);
          if (statusCallback)
            statusCallback("Marble selected. Now click destination.");
          if (selectionChangedCallback) selectionChangedCallback();
          return;
        }
      }
    }

    if (statusCallback)
      statusCallback("Please select one of your own marbles.");
    return;
  }

  // === CASE 3: Card AND marble selected => interpret click as destination ===
  try {
    std::vector<std::pair<BraendiDog::MarbleIdentifier, BraendiDog::Position>>
        movements{{selectedMarble_.value(), pos}};

    BraendiDog::Move move(selectedCardID_,
                          static_cast<size_t>(selectedHandIndex_), movements);

    client_->sendPlayCard(move);
    if (statusCallback)
      statusCallback("Move submitted to server, waiting for response...");
  } catch (const std::exception& ex) {
    if (statusCallback)
      statusCallback(std::string("Failed to build/send move: ") + ex.what());
  }

  clearSelection();
  if (selectionChangedCallback) selectionChangedCallback();
}

void MovePhaseController::onBoardSpotClicked(int spotIndex) {
  // Convenience wrapper for typical track clicks: create a TRACK position with
  // spotIndex and my playerID
  BraendiDog::Position pos(BraendiDog::BoardLocation::TRACK,
                           static_cast<size_t>(spotIndex), myPlayerIndex_);
  onBoardPositionClicked(pos);
}

int MovePhaseController::getSelectedHandIndex() const {
  return selectedHandIndex_;
}

std::optional<BraendiDog::MarbleIdentifier>
MovePhaseController::getSelectedMarble() const {
  return selectedMarble_;
}

void MovePhaseController::clearSelection() {
  selectedHandIndex_ = -1;
  selectedCardID_ = 0;
  selectedMarble_.reset();
}