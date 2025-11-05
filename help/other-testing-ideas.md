# Other Testing Ideas

## Testing Functions Called By Gui Events
One way to test functions triggered by GUI events is by extending the `MainGameFrame` class to expose private methods. This allows direct method calls and behavior verification. For example:

```cpp
// gui.hpp
class MainGameFrame : public wxFrame {
public:
    // ...
    friend class MainFrameTest;  // Grant access to private members

private:
    // ...
};
```

```cpp
// test_game.cpp
#include <wx/event.h>
#include "client/gui.hpp"

class MainFrameTest : public MainGameFrame {
public:
    MainFrameTest(const wxString& title) : MainGameFrame(title) {}
    using MainGameFrame::OnFoldButtonClicked;  // Expose private method
    using MainGameFrame::foldButton;           // Expose private member
};

TEST(GuiTest, OnFoldButtonClicked) {
    MainFrameTest frame("Test Window");
    wxCommandEvent event;
    frame.OnFoldButtonClicked(event);             // Simulate a fold button click
    ASSERT_FALSE(frame.foldButton->IsEnabled());  // Verify behavior
}
```

```cmake
# CMakeLists.txt
# --- Test Executable ---
# Define a test executable for running unit tests.
add_executable(test_game 
    # ..
    src/client/gui.cpp
)
```

## Networking Test
This tests the comunication between client and server by starting a server and a client instance and testing if the client can connect to the server.

```cpp
TEST(NetworkTest, ClientConnectsToServerAndFolds) {
  std::cout.setstate(std::ios_base::failbit);  // disable std::cout

  Server server(12345, 2, 1);
  std::thread serverThread([&]() { server.start(); });

  std::this_thread::sleep_for(
      std::chrono::milliseconds(100));  // Allow server to start

  Client client("127.0.0.1", 12345);

  // Finish the game
  for (int i = 0; i < 3; i++) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    client.sendFold();
  }

  std::this_thread::sleep_for(std::chrono::milliseconds(100));

  server.stop();
  serverThread.join();

  std::cout.clear();  // enable std::cout
}
```

## Full Integration Testing
Full integration testing ensures that all components—such as the server, client, and UI—interact correctly under real-world conditions. This involves setting up a server, connecting clients, and verifying that user actions (such as clicking buttons) produce the expected changes in the system state.

For example, testing the Fold button in an actual multiplayer session:
```cpp
#include <wx/event.h>
#include "client/gui.hpp"
#include "client/client.hpp"
#include "server/server.hpp"

TEST(IntegrationTest, FoldButtonClick) {
    std::cout.setstate(std::ios_base::failbit); // disable std::cout

    Server server(12345, 2, 0);
    std::thread serverThread([&]() { server.start(); });

    std::this_thread::sleep_for(std::chrono::milliseconds(100)); // Allow server to start

    Client alice("127.0.0.1", 12345);
    Client bob("127.0.0.1", 12345);
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    server.stop();
    serverThread.join();

    std::cout.clear(); // enable std::cout
    MainFrameTest frame("Test Window");
    wxCommandEvent event;
    frame.client = alice;
    frame.OnFoldButtonClicked(event);    // Simulate a fold button click
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    ASSERT_TRUE(frame.game.hasPlayerFolded(0));  // Verify behavior
}
```

## Other Possible Tests
* GUI Rendering Tests: Ensure that elements like buttons, labels, and game states render correctly.
* Stress Testing: Simulate multiple concurrent users joining, leaving, and interacting with the game.
