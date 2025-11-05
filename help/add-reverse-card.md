# Adding a Reverse Card to the Game

This guide explains how to add a new Reverse card to the game. The Reverse card has the following properties:

- It has a value of `-1`.
- It can be played on any card.
- It reverses the turn order when played.
- Its image is located at `../assets/lama_-1.png`.

## Step 1: Define the Reverse Card in the Game Logic

Modify the `Card` class in `game.hpp` to ensure that the Reverse card is recognized as a special card.

```cpp
// Card structure
struct Card {
    int value; // Value of the card (-1 for Reverse card, 7 for normal LAMA cards)

    bool isPlayable(const Card& topCard) const {
        return value == topCard.value 
            || value == (topCard.value + 1) 
            || (value == 1 && topCard.value == 7) 
            || value == -1         // Reverse is always playable
            || topCard.value == -1; // Reverse is always playable
    }

    bool operator==(const Card& other) const {
        return value == other.value;
    }
};
```
This ensures:

The Reverse card (value `-1`) can be played on any card.
Any card can be played on top of the Reverse card.

## Step 2: Implement Turn Reversal Logic

Modify `Game::playCard` in `game.cpp` to handle the Reverse card effect.

```cpp
void Game::playCard(size_t playerIndex, int cardValue) {
    Card card{cardValue};
    Player& player = gameState.players.at(playerIndex);

    auto it = std::find(player.hand.begin(), player.hand.end(), card);
    if (it == player.hand.end() || !card.isPlayable(gameState.topCard)) {
        throw std::invalid_argument(
            "Invalid card played (not in hand or not playable)");
    }

    player.hand.erase(it);
    gameState.discardPile.push_back(card);
    gameState.topCard = card;

    if (card.value == -1) {
        reverseTurnOrder();
    }

    if (player.hand.empty()) {
        endRound();
    } else {
        nextPlayer();
    }
}
```

Now, whenever a Reverse card is played, the turn order is reversed.

Implement reverseTurnOrder
Add the following function in game.cpp:

```cpp
void Game::reverseTurnOrder() {
    std::reverse(gameState.players.begin(), gameState.players.end());
}
```

## Step 3: Allow the Reverse Card to be Drawn

Modify `initializeGame` in `game.cpp` to include the Reverse card in the deck.

```cpp
void Game::initializeGame(int numberOfPlayers) {
    // ...

    // Add normal cards
    for (int i = 1; i <= 7; ++i) {
        for (int j = 0; j < 8; ++j) {
            gameState.deck.push_back(Card{i});
        }
    }

    // Add Reverse cards (e.g., 4 Reverse cards per game)
    for (int j = 0; j < 4; ++j) {
        gameState.deck.push_back(Card{-1});
    }

    // Shuffle the deck
    // ...
}
```

## Step 3: Update the Server Logic
No further changes are needed because the game logic already allows playing the Joker as per Card::isPlayable. If there changes were needed, adapt the following code in `server.cpp`.
```cpp
if (actionType == "play") {
    int cardValue = actionJson.at("card");
    game_.playCard(currentPlayerIndex, cardValue);
}
```

## Step 5: Update the Client to Send Reverse Plays

No extra changes are needed as long as the client logic accepts `-1` as a valid card. If changes were needed, adapt `void Client::sendPlay(int cardValue);` in `client.cpp`:

## Step 6: Display the Reverse Card in the GUI

No extra changes are needed as long as the GUI logic accepts `-1` as a valid card, but make sure that `../assets/lama_-1.png` exists.

To show the Reverse card:

```cpp
wxBitmap reverseCard(wxString::Format("../assets/lama_reverse.png", game.getTopCard()), wxBITMAP_TYPE_PNG);
discardPile->SetBitmap(reverseCard);
```

## Step 7: Play the Reverse Card in the GUI

No further changes are needed because the game logic already allows playing the Reverse card. If changes were needed, adapt `void MainGameFrame::OnHandCardClicked(size_t cardIndex);`.

## Step 8: Test the Reverse Card

* Compile and run the server and client.
* Start a game and draw cards until you find the Reverse card.
* Play the Reverse card and verify that the turn order is reversed.
* Ensure that the game correctly updates when a Reverse card is played.

Congratulations! You have successfully added a Reverse card to the game.
