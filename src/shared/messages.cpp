#include "messages.hpp"

#include <iostream>

std::unique_ptr<Message> Message::fromJson(const nlohmann::json &json) {
    try {
        if (!json.contains("action")) {
            std::cerr << "FATAL ERROR in Message::fromJson(): Message missing "
                         "'action' field in JSON: "
                      << json.dump() << std::endl;
            std::abort();
        }

        std::string actionStr = json.at("action").get<std::string>();
        MessageType messageType = stringToMessageType(actionStr);

        switch (messageType) {
            case MessageType::SET_NAME:
                return SetNameMessage::fromJson(json);
            case MessageType::SET_AI_PLAYERS:
                return SetAIPlayersMessage::fromJson(json);
            case MessageType::READY:
                return ReadyMessage::fromJson(json);
            case MessageType::START_GAME:
                return StartGameMessage::fromJson(json);
            case MessageType::PLAY_CARD:
                return PlayCardMessage::fromJson(json);
            case MessageType::DRAW_CARD:
                return DrawCardMessage::fromJson(json);
            case MessageType::FOLD:
                return FoldMessage::fromJson(json);
            case MessageType::AI_PLAYERS_UPDATE:
                return AIPlayersUpdateMessage::fromJson(json);
            case MessageType::PLAYER_LIST_UPDATE:
                return PlayerListUpdateMessage::fromJson(json);
            case MessageType::GAME_START_NOTIFICATION:
                return GameStartNotificationMessage::fromJson(json);
            case MessageType::GAME_STATE_UPDATE:
                return GameStateUpdateMessage::fromJson(json);
            case MessageType::WELCOME:
                return WelcomeMessage::fromJson(json);
        }
        // This should never be reached - all enum values are handled above
        std::cerr << "FATAL ERROR: Message::fromJson() switch reached unreachable code! "
                  << "Unhandled MessageType enum value: " << static_cast<int>(messageType) << std::endl;
        std::abort(); // Crash immediately with message

    } catch (const std::exception &e) {
        std::cerr << "Error parsing message JSON: " << e.what() << std::endl;
        std::abort();
    }
}
