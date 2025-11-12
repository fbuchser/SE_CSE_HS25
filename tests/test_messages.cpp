#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "shared/messages.hpp"

class MessageTest : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
};

// Test PlayCardMessage (message with data)
TEST_F(MessageTest, PlayCardMessageSerialization) {
    // Create original message
    PlayCardMessage originalMessage(5);

    // Serialize to JSON
    nlohmann::json json = originalMessage.toJson();

    // Verify JSON structure
    EXPECT_EQ(json["action"], "play");
    EXPECT_EQ(json["card"], 5);

    // Deserialize back to message
    auto deserializedMessage = Message::fromJson(json);

    // Verify it's the correct type
    EXPECT_EQ(deserializedMessage->getMessageType(), MessageType::PLAY_CARD);

    // Cast and verify data
    auto *playMessage = static_cast<PlayCardMessage *>(deserializedMessage.get());
    EXPECT_EQ(playMessage->card, 5);
}

// Test ReadyMessage (empty message)
TEST_F(MessageTest, ReadyMessageSerialization) {
    // Create original message
    ReadyMessage originalMessage;

    // Serialize to JSON
    nlohmann::json json = originalMessage.toJson();

    // Verify JSON structure
    EXPECT_EQ(json["action"], "ready");
    EXPECT_EQ(json.size(), 1); // Should only contain "action" field

    // Deserialize back to message
    auto deserializedMessage = Message::fromJson(json);

    // Verify it's the correct type
    EXPECT_EQ(deserializedMessage->getMessageType(), MessageType::READY);
}

// Test PlayerListUpdateMessage (complex message with nested data)
TEST_F(MessageTest, PlayerListUpdateMessageSerialization) {
    // Create original message with test data
    std::vector<PlayerInfo> players;
    players.push_back({"Alice", true});
    players.push_back({"Bob", false});
    players.push_back({"Charlie", true});

    PlayerListUpdateMessage originalMessage(players);

    // Serialize to JSON
    nlohmann::json json = originalMessage.toJson();

    // Verify JSON structure
    EXPECT_EQ(json["action"], "update_player_list");
    EXPECT_TRUE(json.contains("players"));
    EXPECT_EQ(json["players"].size(), 3);

    // Verify player data
    EXPECT_EQ(json["players"][0]["name"], "Alice");
    EXPECT_EQ(json["players"][0]["ready"], true);
    EXPECT_EQ(json["players"][1]["name"], "Bob");
    EXPECT_EQ(json["players"][1]["ready"], false);
    EXPECT_EQ(json["players"][2]["name"], "Charlie");
    EXPECT_EQ(json["players"][2]["ready"], true);

    // Deserialize back to message
    auto deserializedMessage = Message::fromJson(json);

    // Verify it's the correct type
    EXPECT_EQ(deserializedMessage->getMessageType(), MessageType::PLAYER_LIST_UPDATE);

    // Cast and verify data
    auto *playerListMessage = static_cast<PlayerListUpdateMessage *>(deserializedMessage.get());
    EXPECT_EQ(playerListMessage->players.size(), 3);
    EXPECT_EQ(playerListMessage->players[0].name, "Alice");
    EXPECT_EQ(playerListMessage->players[0].ready, true);
    EXPECT_EQ(playerListMessage->players[1].name, "Bob");
    EXPECT_EQ(playerListMessage->players[1].ready, false);
    EXPECT_EQ(playerListMessage->players[2].name, "Charlie");
    EXPECT_EQ(playerListMessage->players[2].ready, true);
}
