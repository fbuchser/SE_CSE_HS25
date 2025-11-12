#include "shared/game.hpp"

#include <iostream>
#include <nlohmann/json.hpp>

// Constructor definitions
Game::Game() = default;

Game::Game(int numberOfPlayers) { initializeGame(numberOfPlayers); }

// Game setup
void Game::initializeGame(int numberOfPlayers) {
    gameState.players.clear();
    gameState.players.reserve(numberOfPlayers);

    for (int i = 0; i < numberOfPlayers; ++i) {
        Player player;
        player.name = "Player " + std::to_string(i + 1);
        player.isActive = true;
        gameState.players.push_back(player);
    }

    gameState.currentPlayer = 0;
    gameState.gameStarted = false;

    std::cout << "Game initialized with " << numberOfPlayers << " players" << std::endl;
}

void Game::startGame() {
    if (gameState.players.empty()) {
        throw std::runtime_error("No players in the game to start.");
    }

    gameState.gameStarted = true;
    gameState.currentPlayer = 0;

    std::cout << "Game started with " << gameState.players.size() << " players" << std::endl;

    // TODO: Implement Brändi Dog game start:
    // - Initialize board with marbles in home positions
    // - Shuffle and prepare deck
    // - Deal initial cards
    // - Set up game clock
}

// Utility functions
std::string Game::getPlayerName(size_t playerIndex) const {
    if (playerIndex >= gameState.players.size()) {
        return "Unknown Player";
    }
    return gameState.players.at(playerIndex).name;
}

size_t Game::getPlayerSize() const { return gameState.players.size(); }

size_t Game::getCurrentPlayerIndex() const { return gameState.currentPlayer; }

bool Game::checkEndConditions() const {
    // TODO: Implement Brändi Dog end conditions:
    // - Check if any player has all marbles in finish
    // - Check if only one player remains active
    return false;
}

std::string Game::whoHasWon() const {
    // TODO: Implement Brändi Dog winner determination
    // For now, return empty string
    return "";
}

// Debugging and I/O
void Game::logGameState() const {
    std::cout << "---- Game State ----\n"
              << "Game Started: " << (gameState.gameStarted ? "Yes" : "No") << '\n'
              << "Current Player: " << (gameState.currentPlayer + 1) << '\n'
              << "Number of Players: " << gameState.players.size() << '\n';

    for (size_t i = 0; i < gameState.players.size(); ++i) {
        const auto &player = gameState.players[i];
        std::cout << "  Player " << (i + 1) << ": " << player.name << " (Active: " << (player.isActive ? "Yes" : "No")
                  << ")\n";
    }

    std::cout << "---------------------\n";
}

std::string Game::serializeGameState() const { return nlohmann::json(gameState).dump(); }

void Game::deserializeGameState(const std::string &serializedState) {
    try {
        auto jsonState = nlohmann::json::parse(serializedState);

        // Basic validation
        if (!jsonState.contains("players") || !jsonState["players"].is_array()) {
            throw std::runtime_error("Invalid game state: Missing or malformed 'players'.");
        }

        // Deserialize
        gameState = jsonState.get<GameState>();

        std::cout << "Game state deserialized successfully" << std::endl;
    } catch (const nlohmann::json::exception &e) {
        std::cerr << "JSON deserialization error: " << e.what() << std::endl;
        throw std::runtime_error(std::string("JSON deserialization error: ") + e.what());
    } catch (const std::runtime_error &e) {
        std::cerr << "Game state validation error: " << e.what() << std::endl;
        throw;
    }
}
