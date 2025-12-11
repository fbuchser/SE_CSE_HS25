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
      filteredMoves_({}),
      jokerMoves_({}) {}

void MovePhaseController::onCardClicked(int handIndex) {
  if (!gameState_.isMyTurn(myPlayerIndex_)) {
    if (statusCallback) statusCallback("It's not your turn.");
    return;
  }

  // If clicking the same card, deselect everything
  if (selectedHandIndex_ == handIndex) {
    clearSelection();
    if (statusCallback) statusCallback("Selection cleared.");
    return;
  }

  // SELECT/REPLACE card (even if marble was selected)
  selectedHandIndex_ = handIndex;
  selectedCardID_ =
      gameState_.getPlayers()[myPlayerIndex_].value().getHand()[handIndex];
  selectedMarble_.reset();  // Clear marble selection when switching cards

  // Filter legal moves by selected card
  filterByCard(handIndex);

  if (statusCallback) {
    statusCallback("Card selected. Now select a marble.");
  }
  if (selectionChangedCallback) selectionChangedCallback();
}

std::vector<BraendiDog::Position> MovePhaseController::getPossibleDestinations()
    const {
  std::vector<BraendiDog::Position> destinations;

  // No marble selected, no destinations
  if (!selectedMarble_.has_value()) {
    return destinations;
  }

  // get all possible destinations from filteredMoves_
  for (const auto& move : filteredMoves_) {
    if (move.getMovements().empty()) continue;

    const BraendiDog::Position& dest = move.getMovements()[0].second;

    bool alreadyAdded = false;
    for (const auto& existing : destinations) {
      if (existing.boardLocation == dest.boardLocation &&
          existing.index == dest.index &&
          (dest.boardLocation == BraendiDog::BoardLocation::TRACK ||
           existing.playerID == dest.playerID)) {
        alreadyAdded = true;
        break;
      }
    }

    if (!alreadyAdded) {
      destinations.push_back(dest);
    }
  }

  return destinations;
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
    // Reset to card-filtered moves
    filterByCard(selectedHandIndex_);

    // Try to filter by this marble
    bool hasMovesForMarble = filterByMarble(marbleId.value());

    if (!hasMovesForMarble) {
      if (statusCallback) {
        statusCallback("This marble can't be moved with the selected card.");
      }
      return;  // Don't select the marble
    }

    // Commit the selection
    selectedMarble_ = marbleId.value();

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
  jokerMoves_.clear();
}

void MovePhaseController::filterByCard(int handIndex) {
  filteredMoves_.clear();

  size_t selectedCardID =
      gameState_.getPlayers()[myPlayerIndex_].value().getHand()[handIndex];
  const BraendiDog::Card& selectedCard = gameState_.getDeck()[selectedCardID];

  // // DEBUG: Print what card we're actually looking at
  // std::cout << "DEBUG filterByCard:" << std::endl;
  // std::cout << "  handIndex: " << handIndex << std::endl;
  // std::cout << "  selectedCardID: " << selectedCardID << std::endl;
  // std::cout << "  selectedCard.getRank(): "
  //           << static_cast<int>(selectedCard.getRank()) << std::endl;
  // std::cout << "  Is JOKER? "
  //           << (selectedCard.getRank() == BraendiDog::Rank::JOKER) <<
  //           std::endl;
  // std::cout << "  jokerMoves_ size: " << jokerMoves_.size() << std::endl;
  // std::cout << "  legalMoves_ size: " << legalMoves_.size() << std::endl;

  if (selectedCard.getRank() == BraendiDog::Rank::JOKER) {  // Joker
    filteredMoves_ = jokerMoves_;
    std::cout << "  -> Using jokerMoves_" << std::endl;
  } else {
    std::cout << "  -> Filtering legalMoves_ by handIndex" << std::endl;
    // filters legal Moves by handIndex
    for (const auto& move : legalMoves_) {
      if (move.getHandIndex() == static_cast<size_t>(handIndex)) {
        filteredMoves_.push_back(move);
      } else if (!filteredMoves_.empty()) {
        break;
      }
    }
  }

  std::cout << "  Result: filteredMoves_ size: " << filteredMoves_.size()
            << std::endl;

  if (filteredMoves_.empty()) {
    if (statusCallback) statusCallback("No legal moves for selected card.");
  } else {
    if (statusCallback) statusCallback("Filtered moves by selected card.");
    std::cout << "After card filter: " << filteredMoves_.size() << " moves"
              << std::endl;
  }
}

bool MovePhaseController::filterByMarble(
    const BraendiDog::MarbleIdentifier& marbleId) {
  std::vector<BraendiDog::Move> newFiltered;

  for (const auto& move : filteredMoves_) {
    if (move.getMovements()[0].first.playerID == marbleId.playerID &&
        move.getMovements()[0].first.marbleIdx == marbleId.marbleIdx) {
      newFiltered.push_back(move);
    }
  }

  if (newFiltered.empty()) {
    // Don't update filteredMoves_, return failure
    return false;
  }

  filteredMoves_ = newFiltered;

  if (statusCallback) statusCallback("Filtered moves by selected marble.");
  std::cout << "After marble filter: " << filteredMoves_.size() << " moves"
            << std::endl;

  return true;
}

std::optional<BraendiDog::Move> MovePhaseController::findMatchingMove(
    const BraendiDog::Position& dest) const {
  for (const auto& move : filteredMoves_) {
    const auto& moveDest = move.getMovements()[0].second;

    // Check boardLocation and index
    bool locationMatches = (moveDest.boardLocation == dest.boardLocation &&
                            moveDest.index == dest.index);

    // For HOME and FINISH, also check playerID
    if (dest.boardLocation == BraendiDog::BoardLocation::HOME ||
        dest.boardLocation == BraendiDog::BoardLocation::FINISH) {
      locationMatches = locationMatches && (moveDest.playerID == dest.playerID);
    }

    if (locationMatches) {
      return move;
    }
  }
  return std::nullopt;
}

void MovePhaseController::clearSelection() {
  selectedHandIndex_ = -1;
  selectedCardID_ = -1;
  jokerSelectedRank_ = -1;
  jokerMoves_.clear();
  selectedMarble_.reset();
  filteredMoves_.clear();
  if (selectionChangedCallback) selectionChangedCallback();
}

void MovePhaseController::foldTurn() {
  client_->sendSkipTurn();
  if (statusCallback)
    statusCallback("No moves available, waiting for server...");
}

void MovePhaseController::setJokerRank(int rank, size_t jokerHandIndex) {
  jokerSelectedRank_ = rank;

  // Update joker moves
  jokerMoves_.clear();

  // If no joker rank selected return
  if (jokerSelectedRank_ == -1) {
    return;
  }

  size_t selectedCardID =
      jokerSelectedRank_ -
      1;  // Joker rank to cardID (0-12) (always same suit but arbitrary)
  size_t jID = gameState_.getPlayers()[myPlayerIndex_]
                   .value()
                   .getHand()[jokerHandIndex];  // get joker cardID from hand
  jokerMoves_ = gameState_.computeLegalMoves(std::array<size_t, 3>{
      selectedCardID, jokerHandIndex,
      jID});  // Pass joker cardID and hand index and jID (52 or 53)
}

int MovePhaseController::getJokerRank() const { return jokerSelectedRank_; }

void MovePhaseController::clearJokerRank() { jokerSelectedRank_ = -1; }