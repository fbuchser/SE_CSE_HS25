# Adding a Joker Card to the Game

This guide explains how to add a new Joker card to the game. The Joker card has the following properties:

- It has a value of `0`.
- It can be played at any time.
- Any other card can be played on top of it.
- Its image is located at `../assets/lama_0.png`.

## Step 1: Define the Joker Card in the Game Logic

Modify the `Card` class in `game.hpp` to ensure that the Joker is recognized as a special card.

```cpp
// Card structure
struct Card {
    int value; // Value of the card (7 for LAMA cards, 0 for Joker)

    bool isPlayable(const Card& topCard) const {
        return value == topCard.value 
            || value == (topCard.value + 1) 
            || (value == 1 && topCard.value == 7) 
            || value == 0           // joker is always playable
            || topCard.value == 0;  // joker is always playable
    }

    bool operator==(const Card& other) const {
        return value == other.value;
    }
};
```
This ensures:
* The Joker (value 0) can be played on any card.
* Any card can be played on top of the Joker.

## Step 2: Allow the Joker to be Drawn

Modify initializeGame in game.cpp to include the Joker card in the deck.

```cpp
void Game::initializeGame(int numberOfPlayers) {
    // ...

    // Add normal cards
    for (int i = 1; i <= 7; ++i) {
        for (int j = 0; j < 8; ++j) {
            gameState.deck.push_back(Card{i});
        }
    }

    // Add Jokers (e.g., 2 Jokers per game)
    for (int j = 0; j < 2; ++j) {
        gameState.deck.push_back(Card{0});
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

## Step 4: Update the Client to Send Joker Plays

No extra changes are needed as long as the client logic accepts 0 as a valid card. If there changes were needed, adapt `void Client::sendPlay(int cardValue)`.

## Step 5: Display the Joker in the GUI

No extra changes are needed as long as the gui logic accepts 0 as a valid card, but make sure that ../assets/lama_0.png exists, because the Joker has the value 0.

To show the joker card:

```cpp
wxBitmap jokerCard(wxString::Format("../assets/lama_%d.png", game.getTopCard()), wxBITMAP_TYPE_PNG);
discardPile->SetBitmap(jokerCard);
```

## Step 6: Play the Joker in the GUI

No further changes are needed because the game logic already allows playing the Joker. If there changes were needed, adapt `void MainGameFrame::OnHandCardClicked(size_t cardIndex);`.

## Step 6: Test the Joker Card

Compile and run the server and client.
Start a game and draw cards until you find the Joker.
Play the Joker and verify that any card can be played on top of it.
Ensure that the game correctly updates when a Joker is played.
Congratulations! You have successfully added a Joker card to the game.
