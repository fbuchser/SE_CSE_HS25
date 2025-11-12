#ifndef SERVER_HPP
#define SERVER_HPP

#include <sockpp/tcp_acceptor.h>
#include <sockpp/tcp_socket.h>

#include <nlohmann/json.hpp>
#include <unordered_map>

#include "shared/game.hpp"

/**
 * @class Server
 * @brief Handles the game server, including player connections and game logic.
 *
 * This is a minimal version that handles connection/lobby infrastructure.
 * Game logic should be implemented according to Brändi Dog SDS.
 */
class Server {
public:
    /**
     * @brief Constructs a Server object.
     * @param serverAddress The address of the server.
     * @param port The port number to listen on.
     */
    Server(std::string serverAddress, int port);

    /**
     * @brief Destructs a Server object.
     */
    ~Server();

    /**
     * @brief Starts the server and initializes the game.
     * @throws std::runtime_error if the server fails to start.
     */
    void start();

    /**
     * @brief Stops the server.
     */
    void stop();

    /**
     * @brief Waits for human players to connect.
     * @throws std::runtime_error if connection issues occur.
     */
    void waitForPlayers();

    /**
     * @brief Runs the game loop (placeholder - needs Brändi Dog implementation).
     */
    void run();

    /**
     * @brief Sets the number of AI players.
     * @param count The number of AI players to set.
     */
    void setNumberOfAIPlayers(int count);

    /**
     * @brief Marks a player as ready.
     * @param playerId The ID of the player
     */
    void markPlayerReady(int playerId);

    /**
     * @brief Checks if all players are ready to start the game.
     * @return True if all players are ready, false otherwise.
     */
    bool areAllPlayersReady() const;

private:
    std::unordered_map<int, bool> playerReadyStatus_; ///< Tracks readiness of players
    int port_; ///< Port number for the server.
    std::string serverAddress_; ///< Address of the server.
    int numberOfComputerPlayers_; ///< Number of computer players.
    int numberOfRealPlayers_; ///< Number of human players.
    sockpp::tcp_acceptor acceptor_; ///< TCP acceptor for handling connections.
    std::unordered_map<int, std::unique_ptr<sockpp::tcp_socket>> clients_; ///< Connected clients.
    Game game_; ///< Game instance.
    bool running_ = true; ///< Flag to control server status
    std::vector<std::string> playerNames_; ///< Names of players

    /**
     * @brief Logs a player's action.
     * @param playerIndex The index of the player.
     * @param actionJson The JSON representation of the action.
     */
    void logPlayerAction(int playerIndex, const nlohmann::json &actionJson);

    /**
     * @brief Handles when a new player joins the server.
     * @param sock The connection to the user provided by Sockpp.
     * @param playerCounter The index of the players (will be incremented by one
     * for the newly connected player).
     * @return Returns the new index for the newly connected player.
     */
    int handleNewConnection(sockpp::tcp_socket sock, int &playerCounter);

    /**
     * @brief Processes actions from a connected player.
     * @param playerIndex The index of the player.
     */
    void processPlayerActions(int playerIndex);

    /**
     * @brief Handles post-connection workflow (broadcasts player list).
     * @param playerIndex The index of the newly connected player.
     */
    void handlePostConnection(int playerIndex);

    /**
     * @brief Starts the game when all players are ready.
     */
    void startGame();

    /**
     * @brief Broadcasts the game state to all connected players.
     */
    void broadcastGameState();

    // TODO: Add Brändi Dog game methods:
    // - void handleMoveRequest(int playerId, const Move& move);
    // - void validateMove(const Move& move);
    // - void executeMove(const Move& move);
    // - void checkWinConditions();
    // - void handleCardDeal();
};

#endif // SERVER_HPP
