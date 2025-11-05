# Getting Started Checklist

## 1. Prerequisites
- Follow the installation instructions in the README
    - Install a C++ compiler (e.g. g++/clang++)
    - Install CMake (≥3.15)
    - Install wxWidgets, sockpp, and nlohmann/json (handled by CPM)
    - (Optional) Install Doxygen & Graphviz for documentation

## 2. Clone & Build
1. `git clone <repo-url>`
2. `mkdir build && cd build`
3. `cmake ..`
4. `make -j$(nproc)`

## 3. Run the Server & Client and play the game
- Start the server:
  ```
  ./Server 127.0.0.1 12345
  ```
- Launch one or more clients:
  ```
  ./Client
  ```
- Follow the GUI prompts to enter server address, port, and player name.


## 4. Run Tests
- From the build directory:
  ```
  ./test_game
  ```
- Ensure all unit tests pass.
- Run the test suite (e.g. from VS Code or via the terminal using your project's test runner).
- If tests fail, inspect the failing test(s) and the referenced source files.
- NOTE: There are intentionally broken tests under tests/test_broken.cpp. Investigate the test failures and correct the tests (do NOT modify game source code). The failing tests are designed to make you read the game logic closely.
- After fixing the tests, run the full test suite again to verify all

## 5. Generate Documentation
- At project root:
  ```
  doxygen Doxyfile
  ```
- Open `docs/html/index.html` in your browser.

---

# Obvious Improvements & To-Do
- Center the **Connection** panel on the screen for better UX.
- Add more **unit tests** for:
  - Game actions (playCard, drawCard, foldRound)
  - JSON serialization/deserialization edge cases
  - Client-server handshake and reconnect logic
- Improve **error handling** and display user-friendly messages in the GUI.
- Enhance **logging**:
  - Add log levels (INFO, WARN, ERROR)
  - Write logs to file with rotation
- Expand **integration tests** covering full client-server flows.
- Look at the **CI/CD** and try to understand what it is doing, especially the following tasks:
  - Run tests and lint on each commit
  - Generate docs and UML diagrams
  - Publish code coverage badges
- Update **architecture diagrams** whenever classes change.
- Add **new features** as described in the help folder:
  - Support special cards (Joker, Reverse) in UI
  - CLI mode for non-GUI automation
  - Configuration via environment variables or config file
