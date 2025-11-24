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