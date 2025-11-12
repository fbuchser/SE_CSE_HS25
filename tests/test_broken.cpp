#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "shared/game.hpp"

// Broken test 1:

TEST(BrokenTests, DrawDoesNotAdvancePlayer) {
    Game game(3);
    EXPECT_EQ(game.getCurrentPlayerIndex(), 0);
    game.drawCard(0);
    EXPECT_EQ(game.getCurrentPlayerIndex(), 0);
}

TEST(BrokenTests, CalculatePointsCountsDuplicates) {
    // Construct a minimal valid serialized game state where player 0 has hand
    // {2,2,7}
    nlohmann::json js;
    js["players"] =
            nlohmann::json::array({{{"name", "Tester"},
                                    {"hand", nlohmann::json::array({{{"value", 2}}, {{"value", 2}}, {{"value", 7}}})},
                                    {"penaltyPoints", 0},
                                    {"hasFolded", false}}});
    js["deck"] = nlohmann::json::array();
    js["discardPile"] = nlohmann::json::array();
    js["topCard"] = nlohmann::json::object({{"value", 1}});
    js["currentPlayer"] = 0;

    Game g;
    g.deserializeGameState(js.dump());

    EXPECT_EQ(g.calculatePlayerPoints(0), 14);
}
