#include <gtest/gtest.h>
#include <sockpp/tcp_connector.h>

#include <chrono>
#include <thread>

#include "server/server.hpp"
#include "shared/messages.hpp"

/**
 * @class ServerTest
 * @brief Unit tests for the Server class.
 */
class ServerTest : public ::testing::Test {};

// -----------------------------------------------------------------------------
// BASIC CONSTRUCTION & LIFECYCLE
// -----------------------------------------------------------------------------

TEST_F(ServerTest, ConstructAndDestruct) {
  EXPECT_NO_THROW({ Server server("127.0.0.1", 0, 3); });
}

TEST_F(ServerTest, StartAndStopCleanly) {
  Server server("127.0.0.1", 5001, 2);

  std::thread t([&]() { EXPECT_NO_THROW(server.start()); });

  // Allow server time to initialize
  std::this_thread::sleep_for(std::chrono::milliseconds(200));
  EXPECT_NO_THROW(server.stop());

  if (t.joinable()) t.join();
}

// -----------------------------------------------------------------------------
// CONNECTION HANDLING
// -----------------------------------------------------------------------------

TEST_F(ServerTest, AcceptsSingleClientConnection) {
  const int port = 5002;
  Server server("127.0.0.1", port, 3);

  std::thread t([&]() { server.start(); });
  std::this_thread::sleep_for(std::chrono::milliseconds(200));

  sockpp::tcp_connector conn({"127.0.0.1", port});
  ASSERT_TRUE(conn);  // connection established

  conn.write("ping", 4);
  conn.close();

  EXPECT_NO_THROW(server.stop());
  if (t.joinable()) t.join();
}

// -----------------------------------------------------------------------------
// PLAYER MANAGEMENT
// -----------------------------------------------------------------------------

TEST_F(ServerTest, DefaultNumPlayersZero) {
  Server server("127.0.0.1", 5003, 3);
  EXPECT_EQ(server.getNumPlayers(), 0);
}

TEST_F(ServerTest, SetPlayerReadyAndCheckReadiness) {
  Server server("127.0.0.1", 5004, 3);
  EXPECT_NO_THROW(server.setPlayerReady(0));
  EXPECT_FALSE(server.areAllPlayersReady());
}

// -----------------------------------------------------------------------------
// MULTIPLE CONNECTIONS (Optional Integration)
// -----------------------------------------------------------------------------

TEST_F(ServerTest, HandlesMultipleClients) {
  const int port = 5005;
  Server server("127.0.0.1", 0, 3);

  std::thread t([&]() { server.start(); });
  std::this_thread::sleep_for(std::chrono::milliseconds(200));

  sockpp::tcp_connector conn1({"127.0.0.1", port});
  sockpp::tcp_connector conn2({"127.0.0.1", port});
  EXPECT_TRUE(conn1);
  EXPECT_TRUE(conn2);

  conn1.close();
  conn2.close();

  EXPECT_NO_THROW(server.stop());
  if (t.joinable()) t.join();
}

// -----------------------------------------------------------------------------
// TEST ENTRYPOINT
// -----------------------------------------------------------------------------

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
