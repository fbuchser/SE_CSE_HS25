# Message Specification for Brändi Dog

Based on Software Design Specifications Sections 4.1.1 - 4.1.19

## Message Categories

- **REQ_***: Client-to-Server requests
- **RESP_***: Server-to-Client responses
- **BRDC_***: Server-to-All-Clients broadcasts
- **PRIV_***: Server-to-Specific-Client private messages
- **Meta**: Utility messages (HEARTBEAT, ERROR)

---

## 1. REQ_CONNECT
**Direction:** Client → Server  
**Purpose:** Establishes connection with server and registers player in current session  
**Trigger:** Client::connect() called after user enters username and clicks "Join Game"

**Content:**
```json
{
  "msgType": "REQ_CONNECT",
  "name": "string"  // Player's display name
}
```

**Server Processing:**
- Check if server has available slot
- Check if username is taken
- If valid: assign next available playerID (0-3), create Player instance
- Store mapping: playerID ↔ socket connection

**Expected Response:** RESP_CONNECT  
**Followed By:** BRDC_PLAYER_JOINED (on success)

---

## 2. RESP_CONNECT
**Direction:** Server → Client  
**Purpose:** Acknowledges successful or failed connection attempt  
**Trigger:** Server receives REQ_CONNECT

**Content:**
```json
{
  "msgType": "RESP_CONNECT",
  "success": "bool",      // Whether connection was successful
  "playerId": "size_t",    // Assigned player ID (only if success is true)
  "errorMsg": "string"     // Error description if connection failed (empty if success)
}
```

**Expected Response:** None  
**Followed By:** BRDC_PLAYER_JOINED (on success)

---

## 3. BRDC_PLAYER_JOINED
**Direction:** Server → All Clients  
**Purpose:** Broadcasts new player list to all active clients for display in lobby screen  
**Trigger:** Server successfully processes REQ_CONNECT

**Content:**
```json
{
  "msgType": "BRDC_PLAYER_JOINED",
  "players": {
    "int": "string"  // Map of playerId to username
  }
}
```

**Expected Response:** None

---

## 4. REQ_START_GAME
**Direction:** Client → Server  
**Purpose:** Requests to start the game. Only the first player (host, playerID 0) can initiate this  
**Trigger:** Host clicks "Start Game" button in lobby

**Content:**
```json
{
  "msgType": "REQ_START_GAME",
  "playerId": "size_t"  // ID of requesting player (must be 0)
}
```

**Server Processing:**
- Validate requesting player ID
- Check minimum player count (at least 2 players)
- Call GameState::startGame() initializing board with all player positions in home
- Start game clock

**Expected Response:** RESP_START_GAME  
**Followed By (on success):**
- BRDC_GAME_START to all clients
- PRIV_CARDS_DEALT to each player individually

---

## 5. RESP_START_GAME
**Direction:** Server → Client  
**Purpose:** Confirms whether game has successfully started and provides error message if failed  
**Trigger:** Server receives REQ_START_GAME

**Content:**
```json
{
  "msgType": "RESP_START_GAME",
  "success": "bool",      // Whether game start succeeded
  "errorMsg": "string"    // Error description if request failed
}
```

**Expected Response:** None

---

## 6. BRDC_GAME_START
**Direction:** Server → All Clients  
**Purpose:** Notifies all clients that game has officially started and provides initial game state  
**Trigger:** Server successfully processes REQ_START_GAME

**Content:**
```json
{
  "msgType": "BRDC_GAME_START",
  "gameState": { /* GameState object - see section 4.2 */ }
}
```

**Expected Response:** None

---

## 7. REQ_PLAY_CARD
**Direction:** Client → Server  
**Purpose:** Requests to play a card and execute a move  
**Trigger:** Player selects card, marble, and valid target position

**Content:**
```json
{
  "msgType": "REQ_PLAY_CARD",
  "playerId": "size_t",   // ID of player making the move
  "cardIdx": "size_t",     // Index of card in GameState.deck being played
  "handIdx": "size_t",     // Index of card in player's hand
  "move": {
    "movements": [
      {
        "marblePlayerId": "size_t",    // Owner of the marble
        "marbleIdx": "size_t",          // Index in player's marble array
        "targetLocation": "string",     // BoardLocation enum: "TRACK", "HOME", "FINISH"
        "targetIdx": "size_t",          // Index within the board location
        "targetPlayerId": "size_t"      // Player ID (used for HOME/FINISH locations)
      }
    ]
  }
}
```

**Server Processing:**
- Verify it's the requesting player's turn
- Verify player has the specified card in hand
- Call GameState::validateMove() to check move legality
- If valid: call GameState::executeMove()
- Call GameState::checkPlayerFinished()
- Call GameState::checkGameEnd()
- Call GameState::updateCurrentPlayer()
- Call GameState::checkRoundEnd()
- If round ended: call GameState::startNewRound() and deal new cards

**Expected Response:** RESP_PLAY_CARD  
**Followed By:**
- BRDC_GAMESTATE_UPDATE (always)
- BRDC_PLAYER_FINISHED (if player finished)
- PRIV_CARDS_DEALT to each player (if round ended)
- BRDC_RESULTS (if game ended)

---

## 8. RESP_PLAY_CARD
**Direction:** Server → Client  
**Purpose:** Confirms whether the move was valid and executed  
**Trigger:** Server receives REQ_PLAY_CARD

**Content:**
```json
{
  "msgType": "RESP_PLAY_CARD",
  "success": "bool",      // Whether the move was valid and executed
  "errorMsg": "string"    // Error description if move was invalid
}
```

**Expected Response:** None

---

## 9. REQ_SKIP_TURN
**Direction:** Client → Server  
**Purpose:** Notifies server that player has no playable cards and must skip their turn  
**Trigger:** GameController determines no valid moves available

**Content:**
```json
{
  "msgType": "REQ_SKIP_TURN",
  "playerId": "size_t"  // ID of the player skipping their turn
}
```

**Server Processing:**
- Verify it's the requesting player's turn
- Verify player actually has no valid moves (security check)
- Set activeInRound[playerId] = false
- Call GameState::updateCurrentPlayer()
- Call GameState::checkRoundEnd()
- If round ended: call GameState::startNewRound() and deal new cards

**Expected Response:** RESP_SKIP_TURN  
**Followed By:**
- BRDC_GAMESTATE_UPDATE (always)
- PRIV_CARDS_DEALT to each player (if round ended)

---

## 10. RESP_SKIP_TURN
**Direction:** Server → Client  
**Purpose:** Confirms that skip turn request was processed successfully  
**Trigger:** Server receives REQ_SKIP_TURN

**Content:**
```json
{
  "msgType": "RESP_SKIP_TURN",
  "success": "bool",      // Whether the skip was valid and processed
  "errorMsg": "string"    // Error description if skip was invalid
}
```

**Expected Response:** None

---

## 11. BRDC_GAMESTATE_UPDATE
**Direction:** Server → All Clients  
**Purpose:** Synchronizes all clients with authoritative game state after any change  
**Trigger:**
- After successful REQ_PLAY_CARD execution
- After BRDC_PLAYER_DISCONNECTED (if game continues)
- Any other game state modification

**Content:**
```json
{
  "msgType": "BRDC_GAMESTATE_UPDATE",
  "gameState": { /* GameState object - see section 4.2 */ }
}
```

**Expected Response:** None

---

## 12. PRIV_CARDS_DEALT
**Direction:** Server → Specific Client  
**Purpose:** Privately sends cards dealt to a specific player at start of a round  
**Trigger:**
- Server sends BRDC_GAME_START (initial deal)
- Server sends BRDC_GAMESTATE_UPDATE (if round ended)

**Content:**
```json
{
  "msgType": "PRIV_CARDS_DEALT",
  "playerId": "size_t",  // ID of the recipient player
  "cards": ["size_t"]    // Array of indices of cards in GameState.deck dealt to this player
}
```

**Expected Response:** None

---

## 13. BRDC_PLAYER_FINISHED
**Direction:** Server → All Clients  
**Purpose:** Notifies all clients that a player has successfully moved all marbles to finish positions  
**Trigger:** GameState::checkPlayerFinished() returns true after move execution

**Content:**
```json
{
  "msgType": "BRDC_PLAYER_FINISHED",
  "playerId": "size_t",      // ID of the player who finished
  "username": "string",       // Username of the player who finished
  "finishPosition": "size_t", // Position in leaderboard (0 = first place, 1 = second, etc.)
  "elapsedTime": "size_t"     // Game time in seconds when player finished
}
```

**Expected Response:** None

---

## 14. REQ_DISCONNECT
**Direction:** Client → Server  
**Purpose:** Notifies server that player is voluntarily leaving the game  
**Trigger:** User closes application or clicks "Leave Game" button

**Content:**
```json
{
  "msgType": "REQ_DISCONNECT",
  "playerId": "size_t"  // ID of the disconnecting player
}
```

**Server Processing:**
- Call GameState::resign(playerId) if game is in progress
- Remove player from GameState.players
- Set GameState.activeInGame[playerId] = false
- Remove socket mapping from Server.player_sockets
- Check if game can continue (at least 2 players remaining)
- If game cannot continue, trigger game end

**Expected Response:** RESP_DISCONNECT  
**Followed By:** BRDC_PLAYER_DISCONNECTED to all remaining clients

---

## 15. RESP_DISCONNECT
**Direction:** Server → Client  
**Purpose:** Confirms disconnection request has been processed  
**Trigger:** Server receives REQ_DISCONNECT

**Content:**
```json
{
  "msgType": "RESP_DISCONNECT",
  "success": "bool",      // Whether disconnection was successful (typically always true)
  "errorMsg": "string"    // Error description (typically empty)
}
```

**Expected Response:** None (connection will close)

---

## 16. BRDC_PLAYER_DISCONNECTED
**Direction:** Server → All (remaining) Clients  
**Purpose:** Notifies all connected clients that a player has disconnected  
**Trigger:**
- Server receives REQ_DISCONNECT, OR
- Server detects connection timeout via heartbeat monitoring

**Content:**
```json
{
  "msgType": "BRDC_PLAYER_DISCONNECTED",
  "gameState": { /* GameState object - see section 4.2 */ }
}
```

**Expected Response:** None  
**Followed By:**
- PRIV_CARDS_DEALT (if disconnected player was the only remaining player of the round)

---

## 17. BRDC_RESULTS
**Direction:** Server → All Clients  
**Purpose:** Provides final game results and rankings to all players  
**Trigger:** GameState::checkGameEnd() returns true (only one or zero active players remaining)

**Content:**
```json
{
  "msgType": "BRDC_RESULTS",
  "leaderboard": [
    {
      "playerId": "size_t",
      "username": "string",
      "finishPosition": "size_t",  // 0-3, or -1 if did not finish
      "finishTime": "size_t | null" // seconds, or null if did not finish
    }
  ],
  "totalGameTime": "size_t"  // Total game duration in seconds
}
```

**Server Processing:**
- Call GameState::endGame()
- Stop game clock

**Expected Response:** None

---

## 18. HEARTBEAT
**Direction:** Both (Client ↔ Server)  
**Purpose:** Monitors TCP connection health by exchanging periodic signals  
**Trigger:**
- Client: Periodic timer (every 10 seconds)
- Server: Echo response to received heartbeat

**Content:**
```json
{
  "msgType": "HEARTBEAT",
  "playerId": "size_t",   // ID of the sender
  "timestamp": "size_t"    // Unix timestamp when heartbeat was sent
}
```

**Server Processing:**
- Update last_heartbeats[playerId] with current timestamp
- Echo heartbeat back to sender
- Separate monitoring thread checks for stale heartbeats (>30 seconds)
- If heartbeat timeout detected: call Server::handleDisconnect()

**Expected Response:** HEARTBEAT (echoed back)

---

## 19. ERROR
**Direction:** Server → Client  
**Purpose:** Reports server-side errors not associated with a specific request/response pair  
**Trigger:**
- Internal server error during processing
- Malformed message received
- Protocol violation detected

**Content:**
```json
{
  "msgType": "ERROR",
  "playerId": "size_t",    // ID of affected player (or -1 if not player-specific)
  "errorCode": "size_t",   // Numeric error code for categorization
  "errorMsg": "string"     // Human-readable error description
}
```

**Error Codes:**
- 400: Bad request (malformed JSON)
- 401: Unauthorized action
- 500: Internal server error
- 503: Service unavailable

**Expected Response:** None

---

## GameState Serialization Structure (Section 4.2)

The `gameState` object that appears in BRDC_GAME_START, BRDC_GAMESTATE_UPDATE, and BRDC_PLAYER_DISCONNECTED follows this structure:

```json
{
  "currentPlayer": "size_t",
  "roundStartPlayer": "size_t",
  "roundCardCount": "size_t",
  "lastPlayedCard": "size_t | null",
  "activeInGame": ["bool", "bool", "bool", "bool"],
  "activeInRound": ["bool", "bool", "bool", "bool"],
  "leaderboard": ["int", "int", "int", "int"],
  "elapsedTime": "size_t"
}
```

**Note:** The board is not serialized. After each game state update, the board is initialized empty and filled using the active player's inherent marble object positions.

