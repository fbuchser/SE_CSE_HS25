#include "client/MovePhaseController.hpp"

#include <iostream>
#include <stdexcept>

MovePhaseController::MovePhaseController(Client* client, size_t myPlayerIndex)
    : client_(client), myPlayerIndex_(myPlayerIndex) {}

void MovePhaseController::setPlayerHand(const std::vector<size_t>& hand) {
  hand_ = hand;
  // Reset selection if the selected hand index is no longer valid
  if (selectedHandIndex_ >= static_cast<int>(hand_.size())) {
    clearSelection();
  }
  if (selectionChangedCallback) selectionChangedCallback();
}

void MovePhaseController::setPlayerMarbles(
    const std::vector<std::vector<int>>& marbles) {
  playerMarbles_ = marbles;
  // if previously selected marble moved/invalid -> clear selection
  if (selectedMarble_.has_value()) {
    size_t pid = selectedMarble_->playerID;
    size_t midx = selectedMarble_->marbleIdx;
    if (pid >= playerMarbles_.size() || playerMarbles_[pid][midx] == -1) {
      clearSelection();
    }
  }
  if (selectionChangedCallback) selectionChangedCallback();
}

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

  if (handIndex < 0 || handIndex >= static_cast<int>(hand_.size())) {
    if (statusCallback) statusCallback("Invalid card selection.");
    return;
  }

  // Select the card, reset selected marble
  selectedHandIndex_ = handIndex;
  selectedCardID_ = hand_[handIndex];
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

  // If no card selected: allow selecting one of your marbles (if clicking your
  // marble)
  if (selectedHandIndex_ == -1) {
    // check if the position corresponds to one of my marbles (by comparing spot
    // index on track)
    if (pos.boardLocation == BraendiDog::BoardLocation::TRACK) {
      if (pos.playerID == myPlayerIndex_) {
        // see which marble is at this track index
        if (myPlayerIndex_ < playerMarbles_.size()) {
          for (size_t m = 0; m < playerMarbles_[myPlayerIndex_].size(); ++m) {
            if (playerMarbles_[myPlayerIndex_][m] ==
                static_cast<int>(pos.index)) {
              selectedMarble_ = BraendiDog::MarbleIdentifier(
                  myPlayerIndex_, static_cast<size_t>(m));
              if (statusCallback)
                statusCallback("Marble selected (idx=" + std::to_string(m) +
                               "). Now select a destination with a card.");
              if (selectionChangedCallback) selectionChangedCallback();
              return;
            }
          }
        }
      }
    }

    // Not selecting a marble -> let user know
    if (statusCallback)
      statusCallback(
          "Click a card first to begin a move, or click one of your marbles to "
          "select it.");
    return;
  }

  // If card selected but no marble selected -> try to pick a marble
  if (!selectedMarble_.has_value()) {
    if (pos.boardLocation == BraendiDog::BoardLocation::TRACK &&
        pos.playerID == myPlayerIndex_) {
      // find marble index
      if (myPlayerIndex_ < playerMarbles_.size()) {
        for (size_t m = 0; m < playerMarbles_[myPlayerIndex_].size(); ++m) {
          if (playerMarbles_[myPlayerIndex_][m] ==
              static_cast<int>(pos.index)) {
            selectedMarble_ = BraendiDog::MarbleIdentifier(
                myPlayerIndex_, static_cast<size_t>(m));
            if (statusCallback)
              statusCallback("Marble selected (idx=" + std::to_string(m) +
                             "). Now click destination.");
            if (selectionChangedCallback) selectionChangedCallback();
            return;
          }
        }
      }
    }

    // clicked a non-own marble -> cannot select it
    if (statusCallback)
      statusCallback("Please select one of your own marbles to move.");
    return;
  }

  // At this point card AND marble are selected -> interpret the click as a
  // destination
  try {
    // Basic move builder: a single movement (selectedMarble -> pos)
    std::vector<std::pair<BraendiDog::MarbleIdentifier, BraendiDog::Position>>
        movements;
    movements.push_back({selectedMarble_.value(), pos});

    BraendiDog::Move move(selectedCardID_,
                          static_cast<size_t>(selectedHandIndex_), movements);

    // Fire client send
    client_->sendPlayCard(move);
    if (statusCallback)
      statusCallback("Move submitted to server, waiting for response...");
  } catch (const std::exception& ex) {
    if (statusCallback)
      statusCallback(std::string("Failed to build/send move: ") + ex.what());
  }

  // Clear selections after attempt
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