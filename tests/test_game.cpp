#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "shared/game.hpp"
#include "shared/game_types.hpp"
#include "shared/game_objects.hpp"


using namespace BraendiDog; 

// Test Position creation and equality
TEST(PositionTest, CreateAndCompare) {
    Position pos1(BoardLocation::TRACK, 5, 0);
    Position pos2(BoardLocation::TRACK, 5, 0);
    Position pos3(BoardLocation::HOME, 5, 0);
    
    EXPECT_TRUE(pos1.equals(pos2));   // Same position
    EXPECT_FALSE(pos1.equals(pos3));  // Different location
}

// Test Position JSON round-trip
TEST(PositionTest, JsonSerialization) {
    Position original(BoardLocation::FINISH, 2, 1);
    
    // Serialize to JSON
    auto json = original.toJson();
    
    // Deserialize back
    Position restored = Position::fromJson(json);
    
    // Should be equal
    EXPECT_TRUE(original.equals(restored));
    EXPECT_EQ(restored.index, 2);
    EXPECT_EQ(restored.playerID, 1);
}


// // Test Game Initialization
// TEST(GameTest, Initialization) {
//   Game game(3);

//   EXPECT_EQ(game.getPlayerSize(), 3);
//   for (size_t i = 0; i < game.getPlayerSize(); ++i) {
//     EXPECT_EQ(game.getPlayerHandCardSize(i),
//               6);                           // Each player starts with 6 cards
//     EXPECT_FALSE(game.hasPlayerFolded(i));  // No player should have folded
//   }
//   EXPECT_GT(game.getTopCard(), 0);  // The top card should be initialized
// }

// // Test Drawing a Card
// TEST(GameTest, DrawCard) {
//   Game game(2);

//   size_t initialDeckSize = game.isDrawable() ? game.getPlayerSize() : 0;
//   game.drawCard(0);

//   EXPECT_EQ(game.getPlayerHandCardSize(0), 7);  // Player 0 now has 7 cards
//   EXPECT_TRUE(game.isDrawable());               // Deck should still have cards
//   EXPECT_GT(game.getPlayerHandCardValue(0, 6),
//             0);  // Ensure the new card is valid
// }

// // Test Playing a Valid Card
// TEST(GameTest, PlayValidCard) {
//   Game game(2);

//   int topCardValue = game.getTopCard();
//   for (int i = 0; i < 20; i++)
//     game.drawCard(0);  // Ensure player 0 has a playable card
//   game.playCard(0, topCardValue);

//   EXPECT_EQ(game.getPlayerHandCardSize(0), 25);  // Hand size reduced
//   EXPECT_EQ(game.getTopCard(), topCardValue);    // Top card updated
// }

// // Test Invalid Card Play
// TEST(GameTest, PlayInvalidCardThrows) {
//   Game game(2);

//   EXPECT_THROW(game.playCard(0, -1),
//                std::invalid_argument);  // Invalid card value
//   EXPECT_THROW(game.playCard(0, 99),
//                std::invalid_argument);  // Card not in hand
// }

// // Test Serialization and Deserialization
// TEST(GameTest, SerializeAndDeserialize) {
//   Game game(3);

//   std::string serializedState = game.serializeGameState();
//   Game newGame;
//   newGame.deserializeGameState(serializedState);

//   EXPECT_EQ(newGame.getPlayerSize(), game.getPlayerSize());
//   EXPECT_EQ(newGame.getTopCard(), game.getTopCard());
//   for (size_t i = 0; i < newGame.getPlayerSize(); ++i) {
//     EXPECT_EQ(newGame.getPlayerHandCardSize(i), game.getPlayerHandCardSize(i));
//     EXPECT_EQ(newGame.hasPlayerFolded(i), game.hasPlayerFolded(i));
//   }
// }

// // Test End Conditions
// TEST(GameTest, EndConditions) {
//   Game game(2);

//   game.foldRound(0);  // Simulate player 0 exiting
//   EXPECT_TRUE(game.hasPlayerFolded(0));

//   game.foldRound(1);

//   // Add penalty points to end the game
//   while ((game.getPlayerPoints(0) < 40) && (game.getPlayerPoints(1) < 40)) {
//     game.foldRound(0);
//     game.foldRound(1);
//   }

//   EXPECT_TRUE(game.checkEndConditions());
// }

// // Test Card JSON serialization
// TEST(GameTest, CardJsonSerialization) {
//   Card card{5};
//   nlohmann::json j = card;
//   EXPECT_EQ(j["value"], 5);
//   Card card2 = j.get<Card>();
//   EXPECT_EQ(card2.value, 5);
// }

// // Test Player JSON serialization
// TEST(GameTest, PlayerJsonSerialization) {
//   Player player;
//   player.name = "Alice";
//   player.hand = {{1}, {7}};
//   player.penaltyPoints = 3;
//   player.hasFolded = true;
//   nlohmann::json j = player;
//   EXPECT_EQ(j["name"], "Alice");
//   EXPECT_EQ(j["hand"].size(), 2);
//   EXPECT_EQ(j["penaltyPoints"], 3);
//   EXPECT_EQ(j["hasFolded"], true);
//   Player player2 = j.get<Player>();
//   EXPECT_EQ(player2.name, "Alice");
//   EXPECT_EQ(player2.hand.size(), 2);
//   EXPECT_EQ(player2.penaltyPoints, 3);
//   EXPECT_TRUE(player2.hasFolded);
// }

// // Test GameState JSON round-trip
// TEST(GameTest, GameStateJsonRoundTrip) {
//   GameState gs;
//   gs.players = {{"Bob", {{2}, {3}}, 1, false}};
//   gs.deck = {{4}, {5}};
//   gs.discardPile = {{1}};
//   gs.topCard = {1};
//   gs.currentPlayer = 0;
//   nlohmann::json j = gs;
//   GameState gs2 = j.get<GameState>();
//   EXPECT_EQ(gs2.players.size(), gs.players.size());
//   EXPECT_EQ(gs2.deck.size(), gs.deck.size());
//   EXPECT_EQ(gs2.discardPile.size(), gs.discardPile.size());
//   EXPECT_EQ(gs2.topCard.value, gs.topCard.value);
//   EXPECT_EQ(gs2.currentPlayer, gs.currentPlayer);
// }

// // Test foldRound advances currentPlayer and marks folded
// TEST(GameTest, FoldRoundAdvancesPlayer) {
//   Game game(3);
//   EXPECT_EQ(game.getCurrentPlayerIndex(), 0);
//   game.foldRound(0);
//   EXPECT_TRUE(game.hasPlayerFolded(0));
//   EXPECT_EQ(game.getCurrentPlayerIndex(), 1);
// }
