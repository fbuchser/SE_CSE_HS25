#include "client/client.hpp"

#include <sockpp/tcp_connector.h>

#include <functional>
#include <iostream>
#include <map>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <thread>

#include "shared/messages.hpp"

// Constructor: Establishes a connection to the server
Client::Client(const std::string &serverAddress, const int port, const std::string playerName) {
    // Attempt to connect to the server
    connection = sockpp::tcp_connector({serverAddress, static_cast<in_port_t>(port)});
    if (!connection) {
        throw std::runtime_error("Failed to connect to the server");
    }
    std::cout << "Connected to Server." << std::endl;

    // Buffer to receive initial data from server
    char buf[1024];
    ssize_t n = connection.read(buf, sizeof(buf));
    if (n > 0) {
        std::string message(buf, n);
        nlohmann::json welcomeJson = nlohmann::json::parse(message);
        auto welcomeMessage = Message::fromJson(welcomeJson);
        auto *welcome = static_cast<WelcomeMessage *>(welcomeMessage.get());
        playerIndex = welcome->playerIndex;
    }
    std::cout << "Got Player Index: " << playerIndex << std::endl;

    // Start the listener thread to receive messages from the server
    listenerThread = std::thread(&Client::ServerListener, this);

    sendName(playerName); // Send player name to the server
}

// Destructor: Ensures the listener thread is properly terminated
Client::~Client() {
    if (listenerThread.joinable()) {
        listenerThread.join();
    }
}

void Client::ServerListener() {
    std::string buffer; // Accumulate data here
    char buf[4096];
    while (running) { // Ensure the thread respects the running flag
        try {
            ssize_t n = connection.read(buf, sizeof(buf));
            if (n <= 0) {
                notifyUpdate(""); // Notify GUI of a potential disconnect
                break;
            }

            // Append new data to buffer
            buffer.append(buf, n);

            // Process complete messages (newline-delimited)
            size_t pos;
            while ((pos = buffer.find('\n')) != std::string::npos) {
                std::string message = buffer.substr(0, pos);
                buffer.erase(0, pos + 1); // Remove processed message

                if (!message.empty()) {
                    nlohmann::json receivedJson = nlohmann::json::parse(message);
                    handleServerMessage(receivedJson);
                }
            }

        } catch (const std::exception &ex) {
            std::cerr << "Exception in ServerListener: " << ex.what() << std::endl;
            break;
        }
    }

    std::cout << "Listener thread exiting..." << std::endl;
    running = false; // Securely stop the loop
}

// Centralized server message handler
void Client::handleServerMessage(const nlohmann::json &message) {
    try {
        auto parsedMessage = Message::fromJson(message);
        MessageType messageType = parsedMessage->getMessageType();

        switch (messageType) {
            case MessageType::AI_PLAYERS_UPDATE: {
                auto *aiMessage = static_cast<AIPlayersUpdateMessage *>(parsedMessage.get());
                std::cout << "AI Player Count Updated: " << aiMessage->count << std::endl;
                notifyUpdate(message.dump());
                break;
            }
            case MessageType::PLAYER_LIST_UPDATE: {
                auto *playerListMessage = static_cast<PlayerListUpdateMessage *>(parsedMessage.get());

                // Clear the current list
                playerList_.clear();

                for (const auto &playerInfo: playerListMessage->players) {
                    PlayerStatus player;
                    player.name = playerInfo.name;
                    player.isReady = playerInfo.ready;
                    playerList_.push_back(player);
                }
                notifyUpdate(message.dump());
                break;
            }
            case MessageType::GAME_START_NOTIFICATION: {
                std::cout << "Game started by server!" << std::endl;
                notifyUpdate(message.dump());
                break;
            }
            case MessageType::GAME_STATE_UPDATE: {
                std::cout << "GameStateUpdate triggered \n";
                notifyUpdate(message.dump());
                break;
            }
            case MessageType::WELCOME:
            case MessageType::SET_NAME:
            case MessageType::SET_AI_PLAYERS:
            case MessageType::READY:
            case MessageType::START_GAME:
            case MessageType::PLAY_CARD:
            case MessageType::DRAW_CARD:
            case MessageType::FOLD:
                std::cerr << "Unexpected message type from server: " << static_cast<int>(messageType) << std::endl;
                break;
        }

    } catch (const std::exception &ex) {
        std::cerr << "Error handling server message: " << ex.what() << std::endl;
    }
}

void Client::notifyUpdate(const std::string &message) {
    if (updateCallback) {
        // Check if there's a valid callback set
        updateCallback(message);
    } else {
        // If no callback, store the message for later delivery
        pendingMessage = message;
    }
}

std::vector<PlayerStatus> Client::getPlayerList() const { return playerList_; }

bool Client::areAllPlayersReady() const {
    for (const auto &player: playerList_) {
        if (!player.isReady) {
            return false;
        }
    }
    return true;
}

// Sends a JSON action to the server
void Client::sendAction(nlohmann::json &actionJson) {
    std::string message = actionJson.dump();
    if (connection.write(message) != message.size()) {
        throw std::runtime_error("Failed to send action to server");
    }
}

// Sets a callback function for receiving updates from the server
void Client::setUpdateCallback(std::function<void(const std::string &)> callback) {
    updateCallback = callback;

    // If there was a pending message, send it now
    if (!pendingMessage.empty()) {
        updateCallback(pendingMessage);
        pendingMessage.clear(); // Clear stored message after sending
    }
}

void Client::sendName(const std::string &name) {
    SetNameMessage message(name);
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

// Retrieves the assigned player index from the server
int Client::getPlayerIndex() const { return playerIndex; }

// Sends a "fold" command to the server to indicate the player is leaving
void Client::sendFold() {
    FoldMessage message;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

// Sends a "draw" command to request a new card from the server
void Client::sendDraw() {
    DrawCardMessage message;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

// Sends a "play" command to play a specific card value
void Client::sendPlay(int cardValue) {
    PlayCardMessage message(cardValue);
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

// Sends a "ready" command to indicate the player is ready to play
void Client::sendReady() {
    ReadyMessage message;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

// Sends the number of AI players to be set for the game
void Client::sendSetAIPlayer(unsigned int count) {
    SetAIPlayersMessage message(count);
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

// Sends a "start_game" command to the server to begin the game
void Client::sendStartGame() {
    StartGameMessage message;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}
