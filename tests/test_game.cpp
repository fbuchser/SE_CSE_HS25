#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "shared/game.hpp"
#include "shared/game_objects.hpp"
#include "shared/game_types.hpp"

using namespace BraendiDog;

// Test GameState creation and Getters
TEST(GameStateTest, CreationAndGetters) {
  std::array<std::optional<std::string>, 4> playerNames = {"ID0", "ID1", "ID2",
                                                           std::nullopt};
  BraendiDog::GameState gameState(playerNames);

  EXPECT_EQ(gameState.getPlayers().size(), 4);
  EXPECT_EQ(gameState.getCurrentPlayer(), 0);
  EXPECT_EQ(gameState.getRoundStartPlayer(), 0);
  EXPECT_EQ(gameState.getRoundCardCount(), 6);
  EXPECT_EQ(gameState.getLastPlayedCard(), std::nullopt);
  auto leaderBoardExpected = std::array<size_t, 4>{4, 4, 4, 4};
  EXPECT_EQ(gameState.getLeaderBoard(), leaderBoardExpected);
  EXPECT_EQ(gameState.getDeck().size(), 54);

  EXPECT_EQ(gameState.getActiveInGameCount(), 3);
  EXPECT_EQ(gameState.getActiveInRoundCount(), 3);
  auto activeIndices = gameState.getActivePlayerIndices();
  EXPECT_EQ(activeIndices.size(), 3);
  EXPECT_EQ(activeIndices, std::vector<size_t>({0, 1, 2}));
}

TEST(GameStateTest, DealCards) {
  std::array<std::optional<std::string>, 4> playerNames = {"ID0", "ID1", "ID2",
                                                           "ID3"};
  BraendiDog::GameState gameState(playerNames);

  auto dealtCards = gameState.dealCards();
  EXPECT_EQ(dealtCards.size(), playerNames.size());  // 4 active players

  for (const auto& [playerIndex, cards] : dealtCards) {
    EXPECT_EQ(cards.size(), 6);  // Each player should get 6 cards
  }

  std::set<size_t> allDealtCardIDs;
  for (const auto& [playerIndex, cards] : dealtCards) {
    allDealtCardIDs.insert(cards.begin(), cards.end());
  }
  EXPECT_EQ(
      allDealtCardIDs.size(),
      playerNames.size() *
          gameState.getRoundCardCount());  // All dealt cards should be unique

  auto dealtCards2ndV = gameState.dealCards();
  EXPECT_EQ(dealtCards2ndV.size(), playerNames.size());  // 4 active players
  // Check if one player's entire hand is different
  for (size_t playerIndex = 0; playerIndex < playerNames.size();
       ++playerIndex) {
    EXPECT_NE(dealtCards[playerIndex], dealtCards2ndV[playerIndex]);
  }
}

TEST(GameStateTest, DeckComposition) {
  std::array<std::optional<std::string>, 4> playerNames = {
      "ID0", std::nullopt, std::nullopt, std::nullopt};
  BraendiDog::GameState gameState(playerNames);

  const auto& deck = gameState.getDeck();
  EXPECT_EQ(deck.size(), 54);  // Standard Brändi Dog deck size

  std::map<BraendiDog::Rank, size_t> cardCount;
  for (const auto& card : deck) {
    cardCount[card.getRank()]++;
  }

  // Check for standard ranks
  for (int r = static_cast<int>(Rank::ACE); r <= static_cast<int>(Rank::JOKER);
       ++r) {
    if (static_cast<Rank>(r) == BraendiDog::Rank::JOKER) {
      EXPECT_EQ(cardCount[Rank::JOKER], 2) << "Jokers missing or duplicated";
    } else {
      EXPECT_EQ(cardCount[static_cast<Rank>(r)], 4)
          << "Incorrect count for rank " << static_cast<int>(r);
    }
  }
}

TEST(GameStateTest, JsonSerialization) {
  std::array<std::optional<std::string>, 4> playerNames = {"ID0", std::nullopt,
                                                           "ID2", std::nullopt};
  BraendiDog::GameState originalGameState(playerNames);

  // Serialize to JSON
  nlohmann::json json = originalGameState;

  // Deserialize back
  GameState restoredGameState = json.get<GameState>();

  // Check equality
  EXPECT_EQ(restoredGameState.getPlayers().size(),
            originalGameState.getPlayers().size());
  EXPECT_EQ(restoredGameState.getCurrentPlayer(),
            originalGameState.getCurrentPlayer());
  EXPECT_EQ(restoredGameState.getRoundStartPlayer(),
            originalGameState.getRoundStartPlayer());
  EXPECT_EQ(restoredGameState.getRoundCardCount(),
            originalGameState.getRoundCardCount());
  EXPECT_EQ(restoredGameState.getLastPlayedCard(),
            originalGameState.getLastPlayedCard());
  EXPECT_EQ(restoredGameState.getLeaderBoard(),
            originalGameState.getLeaderBoard());
  EXPECT_EQ(restoredGameState.getDeck(), originalGameState.getDeck());
  EXPECT_EQ(restoredGameState.getActiveInGameCount(),
            originalGameState.getActiveInGameCount());
  EXPECT_EQ(restoredGameState.getActiveInRoundCount(),
            originalGameState.getActiveInRoundCount());
  EXPECT_EQ(restoredGameState.getActivePlayerIndices(),
            originalGameState.getActivePlayerIndices());
}

TEST(MoveComputation, isFieldOccupied) {
  std::array<std::optional<std::string>, 4> playerNames = {
      "ID0", "ID1", std::nullopt, std::nullopt};
  BraendiDog::GameState gameState(playerNames);

  Position pos1(BoardLocation::TRACK, 5, 0);
  Position pos2(BoardLocation::TRACK, 10, 1);

  // Manually set some marble positions
  gameState.getPlayers()[0]->setMarblePosition(0, pos1);  // Player 0, Marble 0
  gameState.getPlayers()[1]->setMarblePosition(0, pos2);  // Player 1, Marble 0

  // Check occupied positions
  auto occupiedMarbleOpt = gameState.isFieldOccupied(pos1);
  ASSERT_TRUE(occupiedMarbleOpt.has_value());
  EXPECT_EQ(occupiedMarbleOpt->playerID, 0);
  EXPECT_EQ(occupiedMarbleOpt->marbleIdx, 0);

  occupiedMarbleOpt = gameState.isFieldOccupied(pos2);
  ASSERT_TRUE(occupiedMarbleOpt.has_value());
  EXPECT_EQ(occupiedMarbleOpt->playerID, 1);
  EXPECT_EQ(occupiedMarbleOpt->marbleIdx, 0);

  // Check unoccupied position
  occupiedMarbleOpt =
      gameState.isFieldOccupied(Position(BoardLocation::TRACK, 15, 2));
  EXPECT_FALSE(occupiedMarbleOpt.has_value());
}

TEST(MoveComputation, validateSimpleMove) {
  std::array<std::optional<std::string>, 4> playerNames = {
      "ID0", "ID1", std::nullopt, std::nullopt};
  BraendiDog::GameState gameState(playerNames);

  Position startPos(BoardLocation::TRACK, 5, 0);
  gameState.getPlayers()[0]->setMarblePosition(0,
                                               startPos);  // Player 0, Marble 0

  // Test moving to unoccupied position
  auto moveResult = gameState.validateMove(0, Card(Rank::FIVE, Suit::HEARTS),
                                           startPos, {MoveType::SIMPLE, 5});
  ASSERT_TRUE(moveResult.has_value());
  EXPECT_EQ(moveResult->size(), 1);
  EXPECT_EQ(moveResult->at(0).second, Position(BoardLocation::TRACK, 10, 0));

  // Test moving to occupied position by own marble
  gameState.getPlayers()[0]->setMarblePosition(
      1,
      Position(BoardLocation::TRACK, 10,
               0));  // Occupy target pos with own marble (Player 0, Marble 1)
  moveResult = gameState.validateMove(0, Card(Rank::FIVE, Suit::HEARTS),
                                      startPos, {MoveType::SIMPLE, 5});
  EXPECT_FALSE(moveResult.has_value());

  // Test moving to occupied position by opponent marble
  gameState.getPlayers()[0]->setMarblePosition(
      1, Position(BoardLocation::HOME, 1,
                  0));  // Move Marble 1 away from the board (back to home)
  gameState.getPlayers()[1]->setMarblePosition(
      0, Position(BoardLocation::TRACK, 10, 0));  // Opponent occupies target
  moveResult = gameState.validateMove(0, Card(Rank::FIVE, Suit::HEARTS),
                                      startPos, {MoveType::SIMPLE, 5});
  ASSERT_TRUE(moveResult.has_value());
  EXPECT_EQ(moveResult->size(), 2);
  EXPECT_EQ(moveResult->at(0).second,
            Position(BoardLocation::TRACK, 10, 0));  // Moving marble new pos
  EXPECT_EQ(moveResult->at(1).second,
            Position(BoardLocation::HOME, 0,
                     1));  // Opponent marble sent home (marbleIdx=0)
}

TEST(MoveComputation, validateStartMove) {
  std::array<std::optional<std::string>, 4> playerNames = {
      "ID0", "ID1", std::nullopt, std::nullopt};
  BraendiDog::GameState gameState(playerNames);

  Position homePos(BoardLocation::HOME, 0, 0);
  Position startFieldPos(BoardLocation::TRACK, gameState.getPlayers()[0]->getStartField(), 0);  // Player 0 start field

  // Test moving from home to unoccupied start field
  auto moveResult = gameState.validateMove(0, Card(Rank::ACE, Suit::SPADES),
                                           homePos, {MoveType::START, 0});
  ASSERT_TRUE(moveResult.has_value());
  EXPECT_EQ(moveResult->size(), 1);
  EXPECT_EQ(moveResult->at(0).second, startFieldPos);

  // Test moving from home to occupied start field by own marble
  gameState.getPlayers()[0]->setMarblePosition(
      1, startFieldPos);  // Occupy start field with own marble (Player 0, Marble 1)
  moveResult = gameState.validateMove(0, Card(Rank::ACE, Suit::SPADES),
                                      homePos, {MoveType::START, 0}); // Check move of Marble 0 to start field
  EXPECT_FALSE(moveResult.has_value());

  // Test moving from home to occupied start field by opponent marble
  gameState.getPlayers()[0]->setMarblePosition(
      1, Position(BoardLocation::HOME, 1,
                  0));  // Move own marble back home (freeing start field)
  gameState.getPlayers()[1]->setMarblePosition(
      0, startFieldPos);  // Opponent occupies start field (Player 1, Marble 0)
  moveResult = gameState.validateMove(0, Card(Rank::ACE, Suit::SPADES),
                                      homePos, {MoveType::START, 0}); // Check move of Player 0 Marble 0 to start field
  ASSERT_TRUE(moveResult.has_value());
  EXPECT_EQ(moveResult->size(), 2);
  EXPECT_EQ(moveResult->at(0).second,
            startFieldPos);                          // Moving marble new pos
  EXPECT_EQ(moveResult->at(1).second,              // Opponent marble sent home
            Position(BoardLocation::HOME, 0, 1));  // marbleIdx=0
}

TEST(MoveComputation, validateSwapMove) {
  std::array<std::optional<std::string>, 4> playerNames = {
      "ID0", "ID1", std::nullopt, std::nullopt};
  BraendiDog::GameState gameState(playerNames);

  Position player0Pos(BoardLocation::TRACK, 20, 0);
  Position player1Pos(BoardLocation::TRACK, 30, 1);

  // Set marble positions
  gameState.getPlayers()[0]->setMarblePosition(0,
                                               player0Pos);  // Player 0, Marble 0
  gameState.getPlayers()[1]->setMarblePosition(0,
                                               player1Pos);  // Player 1, Marble 0

  // Test valid swap move
  auto moveResult = gameState.validateMove(0, Card(Rank::JACK, Suit::DIAMONDS),
                                           player0Pos, {MoveType::SWAP, 0});
  ASSERT_TRUE(moveResult.has_value());
  EXPECT_EQ(moveResult->size(), 2);
  EXPECT_EQ(moveResult->at(0).second,
            player1Pos);  // Player 0 marble moves to Player 1 position
  EXPECT_EQ(moveResult->at(1).second,
            player0Pos);  // Player 1 marble moves to Player 0 position

  // Test invalid swap move (no opponent marbles on track)
  gameState.getPlayers()[1]->setMarblePosition(
      0, Position(BoardLocation::HOME, 0,
                  1));  // Move opponent marble back home (no valid swap target)
  moveResult = gameState.validateMove(0, Card(Rank::JACK, Suit::DIAMONDS),
                                      player0Pos, {MoveType::SWAP, 0});
  EXPECT_FALSE(moveResult.has_value());
}

TEST(MoveComputation, computeLegalMoves) {
  std::array<std::optional<std::string>, 4> playerNames = {
      "ID0", "ID1", std::nullopt, std::nullopt};
  BraendiDog::GameState gameState(playerNames);

  // Setup Player 0
  auto& player0_0 = gameState.getPlayers()[0];
  player0_0->setMarblePosition(0, Position(BoardLocation::TRACK, 5, 0));
  player0_0->setHand({0, 12, 11});  // ACE of CLUBS, KING of CLUBS, QUEEN of CLUBS

  // Compute legal moves for Player 0
  auto legalMoves = gameState.computeLegalMoves();

  // Expecting the following moves:
  // - Move Marble 0 by ACE (1 step)
  // - Move Marble 0 by ACE (11 step)
  // - Move Marble 0 by KING (13 steps)
  // - Move Marble 0 by QUEEN (12 steps)
  // - Move Marble 1 from HOME to start field (ACE)
  // - Move Marble 1 from HOME to start field (KING)
  EXPECT_GE(legalMoves.size(), 6);

  // Setup Player 0 Marble 1 on track to test invalid start move
  auto& player0_1 = gameState.getPlayers()[0];
  player0_1->setMarblePosition(1, Position(BoardLocation::TRACK, 0, 0));

  // Recompute legal moves for Player 0 with Player 1 marble on track
  legalMoves = gameState.computeLegalMoves();
  
  // Expecting the following moves:
  // - Move Marble 0 by ACE (1 step)
  // - Move Marble 0 by ACE (11 step)
  // - Move Marble 0 by KING (13 steps)
  // - Move Marble 0 by QUEEN (12 steps)
  // - Marble 2 from HOME can not move to start field (occupied by own marble)
  EXPECT_GE(legalMoves.size(), 4);

  // Setup Player 0
  player0_1->setMarblePosition(1, Position(BoardLocation::TRACK, 40, 0));  // Move to track location
  // Setup Player 1 Marble 0 on track to test invalid start move
  auto& player1_0 = gameState.getPlayers()[1];
  player1_0->setMarblePosition(0, Position(BoardLocation::TRACK, 20, 1));

  // Setup Player 0 - different hand
  player0_0->setHand({10});  // JACK of CLUBS

  // Recompute legal moves for Player 0 with Player 1 marble on track
  legalMoves = gameState.computeLegalMoves();
  
  // Expecting the following moves:
  // - Swap Marble 0 with Player 1 Marble 0
  // - Swap Marble 1 with Player 1 Marble 0
  EXPECT_GE(legalMoves.size(), 2);
}