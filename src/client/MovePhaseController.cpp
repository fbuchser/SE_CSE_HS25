#include "client/MovePhaseController.hpp"

#include <iostream>
#include <stdexcept>

MovePhaseController::MovePhaseController(Client* client, size_t myPlayerIndex,
                                         BraendiDog::GameState& gameState)
    : client_(client),
      myPlayerIndex_(myPlayerIndex),
      gameState_(gameState),
      selectedHandIndex_(-1),
      selectedCardID_(-1),
      selectedMarble_(std::nullopt),
      legalMoves_({}),
      filteredMoves_({}) {}

void MovePhaseController::onCardClicked(int handIndex) {
  if (!gameState_.isMyTurn(myPlayerIndex_)) {
    if (statusCallback) statusCallback("It's not your turn.");
    return;
  }

  // If card+marble already selected, ignore card clicks
  if (selectedMarble_.has_value()) {
    if (statusCallback) statusCallback("Select destination for your move.");
    return;
  }

  // If clicking the same card, IGNORE
  if (selectedHandIndex_ == handIndex) {
    clearSelection();
    if (statusCallback) statusCallback("Selection cleared.");
    return;  // Do nothing
  }

  // Otherwise, SELECT/REPLACE card
  selectedHandIndex_ = handIndex;
  selectedCardID_ =
      gameState_.getPlayers()[myPlayerIndex_].value().getHand()[handIndex];

  // Filter legal moves by selected card
  filterByCard(handIndex);

  if (statusCallback) {
    statusCallback("Card selected. Now select a marble.");
  }
  if (selectionChangedCallback) selectionChangedCallback();
}

void MovePhaseController::onBoardPositionClicked(
    const BraendiDog::Position& pos) {
  if (!gameState_.isMyTurn(myPlayerIndex_)) {
    if (statusCallback) statusCallback("It's not your turn.");
    return;
  }

  auto marbleId = gameState_.isFieldOccupied(pos);

  // CASE 1: No card selected - ignore clicks
  if (selectedHandIndex_ == -1) {
    if (statusCallback) statusCallback("Select a card first.");
    return;
  }

  // CASE 2: Card selected - either selecting or switching marble
  if (marbleId.has_value() && marbleId->playerID == myPlayerIndex_) {
    // Clicking one of your marbles - select/switch to it
    selectedMarble_ = marbleId.value();

    // Filter moves by this marble
    filterByMarble(marbleId.value());

    if (statusCallback) {
      statusCallback(
          "Marble selected. Click destination or different marble to switch.");
    }
    if (selectionChangedCallback) selectionChangedCallback();
    return;
  }

  // CASE 3: Card selected, trying to click destination without marble
  if (!selectedMarble_.has_value()) {
    if (statusCallback) statusCallback("Select a marble first.");
    return;
  }

  // CASE 4: Card AND marble selected, clicked a destination - SUBMIT
  auto matchingMove = findMatchingMove(pos);
  if (!matchingMove.has_value()) {
    if (statusCallback) statusCallback("No legal move to that destination.");
    return;
  }

  client_->sendPlayCard(matchingMove.value());
  if (statusCallback) statusCallback("Move submitted, waiting for server...");

  clearSelection();
}

int MovePhaseController::getSelectedHandIndex() const {
  return selectedHandIndex_;
}

std::optional<BraendiDog::MarbleIdentifier>
MovePhaseController::getSelectedMarble() const {
  return selectedMarble_;
}

void MovePhaseController::setLegalMoves(
    const std::vector<BraendiDog::Move> moves) {
  legalMoves_ = moves;
  filteredMoves_.clear();
}

void MovePhaseController::filterByCard(int handIndex) {
  filteredMoves_.clear();
  // filters legalMoves_ by handIndex
  for (const auto& move : legalMoves_) {
    if (move.getHandIndex() == static_cast<size_t>(handIndex)) {
      filteredMoves_.push_back(move);
    }
    // if moves were found and hand index no longer matches break because moves
    // are grouped by hand index
    else if (!filteredMoves_.empty()) {
      break;
    }
  }
  if (filteredMoves_.empty()) {
    if (statusCallback) statusCallback("No legal moves for selected card.");
  } else {
    if (statusCallback) statusCallback("Filtered moves by selected card.");
    std::cout << "After card filter: " << filteredMoves_.size() << " moves"
              << std::endl;
  }
}

void MovePhaseController::filterByMarble(
    const BraendiDog::MarbleIdentifier& marbleId) {
  // filters filteredMoves_ by marbleId
  std::vector<BraendiDog::Move> newFiltered;

  for (const auto& move : filteredMoves_) {
    // Check if this move involves the selected marble
    // First movement in move is the actively moved marble
    if (move.getMovements()[0].first.playerID == marbleId.playerID &&
        move.getMovements()[0].first.marbleIdx == marbleId.marbleIdx) {
      newFiltered.push_back(move);
    }
  }

  filteredMoves_ = newFiltered;

  if (filteredMoves_.empty()) {
    if (statusCallback) statusCallback("No legal moves for selected marble.");
  } else {
    if (statusCallback) statusCallback("Filtered moves by selected marble.");
    std::cout << "After marble filter: " << filteredMoves_.size() << " moves"
              << std::endl;
  }
}

std::optional<BraendiDog::Move> MovePhaseController::findMatchingMove(
    const BraendiDog::Position& dest) const {
  // searches filteredMoves_ for a move matching dest
  // searches filteredMoves_ for a move matching dest
  for (const auto& move : filteredMoves_) {
    // Check if this move has the destination
    // First movement in move is the actively moved marble
    if (move.getMovements()[0].second.boardLocation == dest.boardLocation &&
        move.getMovements()[0].second.index == dest.index) {
      return move;
    }
  }
  return std::nullopt;
}

void MovePhaseController::clearSelection() {
  selectedHandIndex_ = -1;
  selectedCardID_ = -1;
  selectedMarble_.reset();
  filteredMoves_.clear();
  if (selectionChangedCallback) selectionChangedCallback();
}