#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <sockpp/tcp_connector.h>

#include <functional>
#include <nlohmann/json.hpp>
#include <string>
#include <thread>

/**
 * @struct Player
 * @brief Represents a player in the game, including their name, and readiness
 * (not game logic)
 */
struct PlayerStatus {
    std::string name; ///< Name of the player.
    bool isReady; ///< Whether the player is ready.
};
/**
 * @class Client
 * @brief Handles the client-side networking and communication with the server.
 */
class Client {
public:
    /**
     * @brief Constructs a Client object and connects to the server.
     * @param serverAddress IP address of the server.
     * @param port Port number to connect to.
     * @param playerName Name of the player.
     * @throws std::runtime_error if connection to the server fails.
     */
    Client(const std::string &serverAddress, const int port, const std::string playerName);

    /**
     * @brief Destructor to properly clean up the client.
     */
    ~Client();

    /**
     * @brief Sends an action to the server.
     * @param actionJson JSON object representing the action.
     */
    void sendAction(nlohmann::json &actionJson);

    /**
     * @brief Sets a callback function to handle incoming server messages.
     * @param callback Function to call when new data is received.
     */
    void setUpdateCallback(std::function<void(const std::string &)> callback);

    /**
     * @brief Gets the player's assigned index from the server.
     * @return Player index as an integer.
     */
    int getPlayerIndex() const;

    /**
     * @brief Sends the player's name to the server.
     * @param playerName The name of the player.
     */
    void sendName(const std::string &playerName);

    /**
     * @brief Sends a "fold" action to the server.
     */
    void sendFold();

    /**
     * @brief Sends a "draw" action to the server.
     */
    void sendDraw();

    /**
     * @brief Sends a "play" action to the server with a specified card.
     * @param cardValue The value of the card to be played.
     */
    void sendPlay(int cardValue);

    /**
     * @brief Sends a ready signal to the server.
     */
    void sendReady();

    /**
     * @brief Sends the number of AI players to play in the game.
     * @param count The number of AI players to set.
     */
    void sendSetAIPlayer(unsigned int count);

    /**
     * @brief Sends the start signal to the server once all players are ready.
     */
    void sendStartGame();

    /**
     * @brief Gets the list of players and their readiness status.
     * @return Vector of player structs containing name and readiness status.
     */
    std::vector<PlayerStatus> getPlayerList() const;

    /**
     * @brief Checks if all players are ready to start the game.
     * @return True if all players are ready, false otherwise.
     */
    bool areAllPlayersReady() const;

private:
    sockpp::tcp_connector connection; ///< TCP connection to the server.
    std::thread listenerThread; ///< Thread to listen for server messages.
    int playerIndex = -1; ///< Player's assigned index from the server.
    std::function<void(const std::string &)> updateCallback; ///< Callback function for received messages.
    std::string pendingMessage; ///< Stores pending message if callback is not yet set.
    bool running = true; ///< Flag for controlling the listener thread loop.

    std::vector<PlayerStatus> playerList_; ///< Local representation of player
                                           ///< list with readiness status.

    /**
     * @brief Continuously listens for messages from the server.
     */
    void ServerListener();

    /**
     * @brief Centralized handler for parsing and acting on server messages.
     * @param message The JSON message received from the server.
     */
    void handleServerMessage(const nlohmann::json &message);

    /**
     * @brief Updates the UI via the GUI callback.
     * @param message The raw message to send to the GUI.
     */
    void notifyUpdate(const std::string &message);
};

#endif // CLIENT_HPP
