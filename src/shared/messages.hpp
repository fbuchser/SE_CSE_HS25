#ifndef MESSAGES_HPP
#define MESSAGES_HPP

#include <iostream>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "game.hpp"

/**
 * @brief Enumeration of all message types in the client-server communication.
 */
enum class MessageType {
    // Server-to-Client messages
    WELCOME,
    AI_PLAYERS_UPDATE,
    PLAYER_LIST_UPDATE,
    GAME_START_NOTIFICATION,
    GAME_STATE_UPDATE,

    // Client-to-Server messages
    SET_NAME,
    SET_AI_PLAYERS,
    READY,
    START_GAME,
    PLAY_CARD,
    DRAW_CARD,
    FOLD
};

/**
 * @brief Converts MessageType enum to string for JSON serialization.
 * @param type The MessageType to convert.
 * @return String representation of the message type.
 */
inline std::string messageTypeToString(MessageType type) {
    switch (type) {
        case MessageType::SET_NAME:
            return "set_name";
        case MessageType::SET_AI_PLAYERS:
            return "set_ai_players";
        case MessageType::READY:
            return "ready";
        case MessageType::START_GAME:
            return "start_game";
        case MessageType::PLAY_CARD:
            return "play";
        case MessageType::DRAW_CARD:
            return "draw";
        case MessageType::FOLD:
            return "fold";
        case MessageType::AI_PLAYERS_UPDATE:
            return "ai_players_update";
        case MessageType::PLAYER_LIST_UPDATE:
            return "update_player_list";
        case MessageType::GAME_START_NOTIFICATION:
            return "game_start_notification";
        case MessageType::GAME_STATE_UPDATE:
            return "GameStateUpdate";
        case MessageType::WELCOME:
            return "welcome";
    }
    // This should never be reached - all enum values are handled above
    std::cerr << "FATAL ERROR in messageTypeToString():Unknown MessageType enum value: " << static_cast<int>(type)
              << std::endl;
    std::abort(); // Crash immediately with message
}

/**
 * @brief Converts string to MessageType enum for JSON deserialization.
 * @param typeStr The string to convert.
 * @return MessageType enum value.
 * @note This function will crash if given an unknown string - all valid message
 * types must be handled.
 */
inline MessageType stringToMessageType(const std::string &typeStr) {
    if (typeStr == "set_name")
        return MessageType::SET_NAME;
    if (typeStr == "set_ai_players")
        return MessageType::SET_AI_PLAYERS;
    if (typeStr == "ai_players_update")
        return MessageType::AI_PLAYERS_UPDATE;
    if (typeStr == "ready")
        return MessageType::READY;
    if (typeStr == "start_game")
        return MessageType::START_GAME;
    if (typeStr == "play")
        return MessageType::PLAY_CARD;
    if (typeStr == "draw")
        return MessageType::DRAW_CARD;
    if (typeStr == "fold")
        return MessageType::FOLD;
    if (typeStr == "update_player_list")
        return MessageType::PLAYER_LIST_UPDATE;
    if (typeStr == "game_start_notification")
        return MessageType::GAME_START_NOTIFICATION;
    if (typeStr == "GameStateUpdate")
        return MessageType::GAME_STATE_UPDATE;
    if (typeStr == "welcome")
        return MessageType::WELCOME;

    // Unknown string - crash with informative message
    std::cerr << "FATAL ERROR in stringToMessageType(): Unknown action string: '" << typeStr << "'" << std::endl;
    std::abort();
}

/**
 * @brief Base class for all messages in the client-server communication.
 *
 * Provides common functionality for message type identification and JSON
 * serialization. All messages contain a discriminator field to identify the
 * concrete message type.
 */
class Message {
public:
    /**
     * @brief Virtual destructor for proper inheritance cleanup.
     */
    virtual ~Message() = default;

    /**
     * @brief Gets the message type identifier.
     * @return MessageType enum identifying the specific message type.
     */
    virtual MessageType getMessageType() const = 0;

    /**
     * @brief Serializes the message to JSON.
     * @return JSON representation of the message.
     */
    virtual nlohmann::json toJson() const = 0;

    /**
     * @brief Creates a Message instance from JSON data.
     * @param json The JSON data to parse.
     * @return Unique pointer to the created message, or nullptr if parsing fails.
     */
    static std::unique_ptr<Message> fromJson(const nlohmann::json &json);

    /**
     * @brief Template method to deserialize any message type from JSON.
     * @param json The JSON data to parse.
     * @return Unique pointer to the created message. Crashes if parsing fails.
     */
    template<typename T>
    static std::unique_ptr<T> fromJsonImpl(const nlohmann::json &json) {
        try {
            auto msg = std::make_unique<T>();
            json.get_to(*msg);
            return msg;
        } catch (const std::exception &e) {
            std::cerr << "FATAL ERROR in Message::fromJsonImpl(): Failed to "
                         "deserialize message of type "
                      << typeid(T).name() << " from JSON: " << json.dump() << " Error: " << e.what() << std::endl;
            std::abort();
        }
    }

protected:
    /**
     * @brief Helper to add the message type to JSON.
     * @param json The JSON object to modify.
     * @param messageType The message type to add.
     */
    static void addMessageType(nlohmann::json &json, MessageType messageType) {
        json["action"] = messageTypeToString(messageType);
    }
};

/**
 * @brief Macro to implement standard toJson() method for messages with fields.
 */
#define IMPLEMENT_MESSAGE_TOJSON()                                                                                     \
    nlohmann::json toJson() const override {                                                                           \
        nlohmann::json json;                                                                                           \
        addMessageType(json, getMessageType());                                                                        \
        nlohmann::json data = *this;                                                                                   \
        json.update(data);                                                                                             \
        return json;                                                                                                   \
    }

/**
 * @brief Macro to implement standard toJson() method for messages without
 * fields.
 */
#define IMPLEMENT_EMPTY_MESSAGE_TOJSON()                                                                               \
    nlohmann::json toJson() const override {                                                                           \
        nlohmann::json json;                                                                                           \
        addMessageType(json, getMessageType());                                                                        \
        return json;                                                                                                   \
    }

// ==================== CLIENT-TO-SERVER MESSAGES ====================

/**
 * @brief Message to set the player's name.
 */
class SetNameMessage : public Message {
public:
    std::string name;

    explicit SetNameMessage(const std::string &playerName) : name(playerName) {}
    SetNameMessage() = default;

    MessageType getMessageType() const override { return MessageType::SET_NAME; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<SetNameMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<SetNameMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(SetNameMessage, name)
};

/**
 * @brief Message to set the number of AI players.
 */
class SetAIPlayersMessage : public Message {
public:
    unsigned int count;

    explicit SetAIPlayersMessage(unsigned int aiCount) : count(aiCount) {}
    SetAIPlayersMessage() = default;

    MessageType getMessageType() const override { return MessageType::SET_AI_PLAYERS; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<SetAIPlayersMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<SetAIPlayersMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(SetAIPlayersMessage, count)
};

/**
 * @brief Message indicating the player is ready.
 */
class ReadyMessage : public Message {
public:
    ReadyMessage() = default;

    MessageType getMessageType() const override { return MessageType::READY; }
    IMPLEMENT_EMPTY_MESSAGE_TOJSON()

    static std::unique_ptr<ReadyMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<ReadyMessage>(json);
    }

    // No fields to serialize - empty implementation
    friend void to_json(nlohmann::json &j, const ReadyMessage &m) { (void) m; }
    friend void from_json(const nlohmann::json &j, ReadyMessage &m) {
        (void) j;
        (void) m;
    }
};

/**
 * @brief Message to start the game.
 */
class StartGameMessage : public Message {
public:
    StartGameMessage() = default;

    MessageType getMessageType() const override { return MessageType::START_GAME; }
    IMPLEMENT_EMPTY_MESSAGE_TOJSON()

    static std::unique_ptr<StartGameMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<StartGameMessage>(json);
    }

    // No fields to serialize - empty implementation
    friend void to_json(nlohmann::json &j, const StartGameMessage &m) { (void) m; }
    friend void from_json(const nlohmann::json &j, StartGameMessage &m) {
        (void) j;
        (void) m;
    }
};

/**
 * @brief Message to play a card.
 */
class PlayCardMessage : public Message {
public:
    int card; // Field name should match JSON key

    explicit PlayCardMessage(int cardVal) : card(cardVal) {}
    PlayCardMessage() = default;

    MessageType getMessageType() const override { return MessageType::PLAY_CARD; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<PlayCardMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<PlayCardMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(PlayCardMessage, card)
};

/**
 * @brief Message to draw a card.
 */
class DrawCardMessage : public Message {
public:
    DrawCardMessage() = default;

    MessageType getMessageType() const override { return MessageType::DRAW_CARD; }
    IMPLEMENT_EMPTY_MESSAGE_TOJSON()

    static std::unique_ptr<DrawCardMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<DrawCardMessage>(json);
    }

    // No fields to serialize - empty implementation
    friend void to_json(nlohmann::json &j, const DrawCardMessage &m) { (void) m; }
    friend void from_json(const nlohmann::json &j, DrawCardMessage &m) {
        (void) j;
        (void) m;
    }
};

/**
 * @brief Message to fold from the current round.
 */
class FoldMessage : public Message {
public:
    FoldMessage() = default;

    MessageType getMessageType() const override { return MessageType::FOLD; }
    IMPLEMENT_EMPTY_MESSAGE_TOJSON()

    static std::unique_ptr<FoldMessage> fromJson(const nlohmann::json &json) { return fromJsonImpl<FoldMessage>(json); }

    // No fields to serialize - empty implementation
    friend void to_json(nlohmann::json &j, const FoldMessage &m) { (void) m; }
    friend void from_json(const nlohmann::json &j, FoldMessage &m) {
        (void) j;
        (void) m;
    }
};

// ==================== SERVER-TO-CLIENT MESSAGES ====================

/**
 * @brief Player status information for player list updates.
 */
struct PlayerInfo {
    std::string name;
    bool ready = false;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(PlayerInfo, name, ready)
};

/**
 * @brief Message to update the AI player count (server-to-client).
 */
class AIPlayersUpdateMessage : public Message {
public:
    unsigned int count;

    explicit AIPlayersUpdateMessage(unsigned int aiCount) : count(aiCount) {}
    AIPlayersUpdateMessage() = default;

    MessageType getMessageType() const override { return MessageType::AI_PLAYERS_UPDATE; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<AIPlayersUpdateMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<AIPlayersUpdateMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(AIPlayersUpdateMessage, count)
};

/**
 * @brief Message to update the player list.
 */
class PlayerListUpdateMessage : public Message {
public:
    std::vector<PlayerInfo> players;

    explicit PlayerListUpdateMessage(const std::vector<PlayerInfo> &playerList) : players(playerList) {}
    PlayerListUpdateMessage() = default;

    MessageType getMessageType() const override { return MessageType::PLAYER_LIST_UPDATE; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<PlayerListUpdateMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<PlayerListUpdateMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(PlayerListUpdateMessage, players)
};

/**
 * @brief Message to notify that the game is starting.
 */
class GameStartNotificationMessage : public Message {
public:
    std::string num_AI_Players;
    std::string num_Real_Players;

    GameStartNotificationMessage(unsigned int aiPlayers, unsigned int realPlayers) :
        num_AI_Players(std::to_string(aiPlayers)), num_Real_Players(std::to_string(realPlayers)) {}
    GameStartNotificationMessage() = default;

    MessageType getMessageType() const override { return MessageType::GAME_START_NOTIFICATION; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<GameStartNotificationMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<GameStartNotificationMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(GameStartNotificationMessage, num_AI_Players, num_Real_Players)
};

/**
 * @brief Message to update the game state.
 */
class GameStateUpdateMessage : public Message {
public:
    ::GameState GameState; // Use global GameState type, field name matches JSON

    explicit GameStateUpdateMessage(const ::GameState &state) : GameState(state) {}
    GameStateUpdateMessage() = default;

    MessageType getMessageType() const override { return MessageType::GAME_STATE_UPDATE; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<GameStateUpdateMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<GameStateUpdateMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(GameStateUpdateMessage, GameState)
};

/**
 * @brief Welcome message sent to new connections.
 */
class WelcomeMessage : public Message {
public:
    int playerIndex;

    explicit WelcomeMessage(int index) : playerIndex(index) {}
    WelcomeMessage() = default;

    MessageType getMessageType() const override { return MessageType::WELCOME; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<WelcomeMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<WelcomeMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(WelcomeMessage, playerIndex)
};

#endif // MESSAGES_HPP
