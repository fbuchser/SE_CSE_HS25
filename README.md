![Lama-logo](./assets/lama_logo.png)

[![Tests](https://gitlab.inf.ethz.ch/PRV-LECTURERS/exercises/se_cse/2025-lama-project/-/raw/site/testing-badge.svg)](https://gitlab.inf.ethz.ch/PRV-LECTURERS/exercises/se_cse/2025-lama-project/-/pipelines)
[![Coverage](https://gitlab.inf.ethz.ch/PRV-LECTURERS/exercises/se_cse/2025-lama-project/-/raw/site/coverage-badge.svg)](https://gitlab.inf.ethz.ch/PRV-LECTURERS/exercises/se_cse/2025-lama-project/-/pipelines)

This project is a C++ implementation of the card game *LAMA*®️ by AMIGO™️. It is open-source and serves as a template for the project in the ETH course *Software Engineering*. All parts of this template may be reused for your own game project.

> Quick Note: Although the correct spelling of the camel like animal in English is Lama, in Spanish, one would write it with two l's, i.e., llama. Which is pronounced I-ama.

---

## Project Structure

* [`assets`](assets): Contains image files for the graphical user interface (GUI) and the documentation website.
* [`help`](help): Additional documentation and guides. Includes a quick checklist and suggested improvements to better understand the project structure.
* [`src`](src): Source code of the LAMA game (.cpp and .hpp files).
* [`tests`](tests): Unit tests for the core game logic.
* [`diagrams`](diagrams): UML diagrams that visualize how the classes interact.
* **Root files**:

  * [`CMakeLists.txt`](CMakeLists.txt): Build configuration file.
  * [`.gitlab-ci.yml`](.gitlab-ci.yml): GitLab CI pipeline config. It builds the project, runs tests, generates badges (see top), and updates the documentation on GitLab Pages.
  * [`Doxyfile`](Doxyfile): Configuration file for Doxygen documentation.
  * [`.gitignore`](.gitignore): Lists files and folders to exclude from version control.

---

## Game Rules

For a complete overview, refer to the official [LAMA rulebook](https://www.amigo.games/wp-content/uploads/2024/08/19420-031-2019-Lama_Manual_002_LAYOUT1.pdf).

The game consists of cards with values from 1 to 6, plus special lama cards. On each turn, players choose one of three actions:

* Play a card
* Draw a card
* Quit the round

A card can be played only if it matches the top discard in value or is exactly one higher (e.g., a 3 can follow a 2 or another 3).
lama cards can follow a 6 or another lama, and 1s can be played on top of lamas.

The round ends when:

* A player has played all their cards, or
* All players have quit

Unplayed cards count as penalty points — but each value only counts once per round. lama cards are worth 10 points.
If a player discards all their cards, they may deduct one penalty point.
The game ends when a player reaches 40 points. The winner is the player with the fewest points.

---

## Key Technologies

* **wxWidgets** – GUI
* **sockpp** – TCP networking
* **nlohmann/json** – JSON serialization
* **googletest** – Unit testing

To adapt this template to a different game, basic knowledge of **wxWidgets** and **JSON serialization** is sufficient.
If issues arise, consult the teaching assistants during the exercise sessions.

> **Tip**: Install and familiarize yourself with **Doxygen** and **Graphviz** to generate the documentation. See the *Documentation* section.

---

## Installation & Setup

We recommend **Ubuntu** as the primary platform, but the project also works on **Windows 11** and **macOS (Intel/Apple Silicon)**. If you encounter any warnings  CMake, you can ignore them for now.

---

### Ubuntu

Tested on **Ubuntu 24.04**, but other versions should also work.

**Install system dependencies:**

```sh
sudo apt update
sudo apt install -y clang-format cmake git gnupg g++ clang libgtk-3-dev
```

**To generate documentation, additionally install:**

```sh
sudo apt install doxygen graphviz
```

**Clone the repository:**

```sh
cd <your/local/folder>
git clone https://gitlab.inf.ethz.ch/PRV-LECTURERS/exercises/se_cse/2025-lama-project.git
```

**First-Time Compilation:**

We use CPM (CMake Package Manager), which downloads and builds dependencies automatically. First-time builds may take longer.

```sh
mkdir build
cd build
cmake ..
make -j$(nproc)
```

**Start the server:**

```sh
./Server 127.0.0.1 12345
```

**Run a client (in a second terminal):**

```sh
./Client
```

You can run multiple clients locally or connect over a local network.

---

### Windows

We strongly recommend using **Windows Subsystem for Linux (WSL)**.
To check your WSL version, run in PowerShell:

```sh
wsl --version
```

If not installed, follow the [official WSL installation guide](https://learn.microsoft.com/en-us/windows/wsl/install).
Use the default Ubuntu distribution.

> **Why WSL version matters:**
>
> * **WSL 1**: Fast access to Windows files (e.g., `C:\Users\...`), slower for Linux files
> * **WSL 2**: Faster within Linux filesystem, slower for Windows files
>
> For faster builds, store the repo in the file system best suited to your WSL version.

**Recommended clone locations:**

* **WSL 1**: Clone to `C:\Users\<You>\Documents\Lama`
* **WSL 2**: Clone to `~/lama` within the Linux environment

Once cloned, start WSL, navigate to the folder, and follow the Ubuntu instructions above.

---

### macOS

On macOS we use *Homebrew's wxWidgets*. It should work on Apple Silion and Intel.

**Install Prerequisites**
```bash
xcode-select --install
brew install cmake wxwidgets clang-format doxygen graphviz
```

**Configure & build**
```bash
mkdir build
cd build
cmake ..
make -j$(nproc)
```

---

## Recompiling the Code

To recompile after changes:

```sh
cd build
make
```

---

## Using CLion

[CLion](https://www.jetbrains.com/clion/) is a full-featured C++ IDE. ETH students can access it for free.
Follow the setup guide [here](https://readme.phys.ethz.ch/documentation/jetbrains_edu_account/).

CLion offers many quality-of-life features for C++ development. We recommend getting familiar with it, though depending on your OS, another editor may be better suited.

> **Note for Windows Users**:
> CLion setup can be tricky under Windows. If configuration fails, you may find it easier to build and run the game via a WSL terminal.

**CLion Setup Steps:**

* Open CLion
* `File > Open...` → Select the project folder
* `Build > Build All in 'Debug'`
* Wait for compilation of `Server`, `Client`, and `test_game` executables

---

## Running the Game & Tests

Once compiled, the following executables will appear in the `build/` directory:

* Server: `./Server <address> <port>`
* Client: `./Client`
* Tests: `./test_game`

> Use `./Server 127.0.0.1 12345` as a default value. Other values may also work depending on your system/network.
---
Alternatively, you can run the bash script `start.sh`, which will start the server and two clients.

## Code Formatting

We follow the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html) and use `clang-format`.

To format the code:

```sh
clang-format -style=google -i $(find src tests -name "*.cpp" -o -name "*.hpp")
```

---

## Documentation

Clear documentation improves knowledge transfer between developers.
This project uses [Doxygen](https://doxygen.nl/) to generate both a website and a LaTeX document from inline comments.

If installed, generate documentation locally by running:

```sh
doxygen Doxyfile
```

You can then view the documentation by:

* Opening `docs/html/index.html` in a browser, or
* Installing the "Live Server" extension in VSCode and selecting “Go Live” on the file

If your pipeline runs successfully, GitLab will also serve the latest version of your documentation under [<your-GitLab-Repo-URL>/-/tree/site/docs/](https://gitlab.inf.ethz.ch/PRV-LECTURERS/exercises/se_cse/2025-lama-project/-/tree/site/docs). You can download it as a zip and browse it similarily as if you had generated it yourself.

---

## Guides

See the [`help`](help) directory for:

* [How to add a Joker card](help/add-joker-card.md)
* [How to add a Reverse card](help/add-reverse-card.md)
* [Architecture Overview](help/architecture-description.md)
* [Other testing ideas](help/other-testing-ideas.md)
* [Getting started checklist](help/getting-started.md)

---

## Dependency Management

We use [CPM.cmake](https://github.com/cpm-cmake/CPM.cmake), a modern C++ package manager that integrates with CMake.

To add a new dependency:

```cmake
CPMAddPackage(
    NAME <LibraryName>
    GITHUB_REPOSITORY <GitHub-Repository>
    VERSION <Version>
)
```
