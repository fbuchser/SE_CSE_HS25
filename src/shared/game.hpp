#ifndef GAME_HPP
#define GAME_HPP

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

/**
 * @brief Minimal Player representation for Brändi Dog.
 * TODO: Replace with full Brändi Dog player structure from SDS.
 */
struct Player {
    std::string name; ///< Name of the player.
    bool isActive = true; ///< Whether player is still in the game.

    // TODO: Add Brändi Dog specific attributes:
    // - Marble positions
    // - Card hand (as card indices)
    // - Player ID
};

/**
 * @brief Minimal GameState representation.
 * TODO: Replace with full Brändi Dog game state from SDS.
 */
struct GameState {
    std::vector<Player> players; ///< List of players in the game.
    size_t currentPlayer = 0; ///< Index of the current player.
    bool gameStarted = false; ///< Whether the game has started.

    // TODO: Add Brändi Dog specific state:
    // - Board state (track, home, finish positions)
    // - Deck
    // - Round information
    // - Game clock
};

/**
 * @brief Minimal Game class - placeholder for Brändi Dog implementation.
 *
 * This is a gutted version that provides minimal functionality to keep
 * the server/client infrastructure working while Brändi Dog game logic
 * is implemented according to the SDS.
 */
class Game {
public:
    /**
     * @brief Default constructor.
     */
    Game();

    /**
     * @brief Constructs a game instance with a specified number of players.
     * @param numberOfPlayers The number of players in the game.
     */
    explicit Game(int numberOfPlayers);

    GameState gameState; ///< Stores the current game state.

    // Minimal game actions (stubs)

    /**
     * @brief Starts the game.
     * TODO: Implement Brändi Dog game start logic.
     */
    void startGame();

    // Minimal utility functions

    /**
     * @brief Gets the name of a player.
     * @param playerIndex The index of the player.
     * @return The player's name.
     */
    std::string getPlayerName(size_t playerIndex) const;

    /**
     * @brief Gets the total number of players.
     * @return The number of players.
     */
    size_t getPlayerSize() const;

    /**
     * @brief Gets the index of the current player.
     * @return The current player index.
     */
    size_t getCurrentPlayerIndex() const;

    /**
     * @brief Checks if the game has ended.
     * @return Always returns false (stub).
     * TODO: Implement Brändi Dog end condition checking.
     */
    bool checkEndConditions() const;

    /**
     * @brief Gets the winner name.
     * @return Empty string (stub).
     * TODO: Implement Brändi Dog winner determination.
     */
    std::string whoHasWon() const;

    // Serialization

    /**
     * @brief Serializes the game state to JSON.
     * @return JSON string of game state.
     */
    std::string serializeGameState() const;

    /**
     * @brief Deserializes game state from JSON.
     * @param serializedState JSON string containing game state.
     */
    void deserializeGameState(const std::string &serializedState);

    /**
     * @brief Logs the current game state (for debugging).
     */
    void logGameState() const;

private:
    /**
     * @brief Initializes the game with players.
     * @param numberOfPlayers Number of players to create.
     */
    void initializeGame(int numberOfPlayers);
};

// JSON serialization functions

inline void to_json(nlohmann::json &j, const Player &player) {
    j = nlohmann::json{{"name", player.name}, {"isActive", player.isActive}};
}

inline void from_json(const nlohmann::json &j, Player &player) {
    j.at("name").get_to(player.name);
    if (j.contains("isActive")) {
        j.at("isActive").get_to(player.isActive);
    }
}

inline void to_json(nlohmann::json &j, const GameState &gameState) {
    j = nlohmann::json{{"players", gameState.players},
                       {"currentPlayer", gameState.currentPlayer},
                       {"gameStarted", gameState.gameStarted}};
}

inline void from_json(const nlohmann::json &j, GameState &gameState) {
    j.at("players").get_to(gameState.players);
    j.at("currentPlayer").get_to(gameState.currentPlayer);
    if (j.contains("gameStarted")) {
        j.at("gameStarted").get_to(gameState.gameStarted);
    }
}

#endif // GAME_HPP
