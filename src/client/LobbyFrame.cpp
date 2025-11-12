#include "LobbyFrame.hpp"

#include "shared/messages.hpp"

// Lobby Frame
LobbyFrame::LobbyFrame(wxWindow *parent, Client *client) :
    wxFrame(nullptr, wxID_ANY, "Game Lobby", wxDefaultPosition, wxSize(700, 300)), client(client) {
    auto mainSizer = new wxBoxSizer(wxVERTICAL);

    playerList = new wxListBox(this, wxID_ANY);
    mainSizer->Add(playerList, 1, wxALL | wxEXPAND, 10);

  // // Computer Player Count Controls
  // aiCountField = new wxSpinCtrl(
  //     this, 1, "Number of Computer Players", wxDefaultPosition, wxSize(150,
  //     -1), wxSP_ARROW_KEYS, 0, 6, 0);  // Change to SpinCtrl
  // auto setAIButton = new wxButton(this, wxID_ANY, "Set Computer Players");
  // setAIButton->Bind(wxEVT_BUTTON, &LobbyFrame::OnSetAIButtonClicked, this);

  // auto aiSizer = new wxBoxSizer(wxHORIZONTAL);
  // aiSizer->Add(aiCountField, 1, wxALL | wxEXPAND, 5);
  // aiSizer->Add(setAIButton, 0, wxALL, 5);
  // mainSizer->Add(aiSizer, 0, wxALL | wxEXPAND, 0);

    // Ready Button
    auto readyButton = new wxButton(this, wxID_ANY, "Ready");
    readyButton->Bind(wxEVT_BUTTON, &LobbyFrame::OnReadyButtonClicked, this);
    mainSizer->Add(readyButton, 0, wxALIGN_CENTER | wxALL, 5);

    // Start Game Button (Initially Disabled)
    startGameButton = new wxButton(this, wxID_ANY, "Start Game");
    startGameButton->Bind(wxEVT_BUTTON, &LobbyFrame::OnStartGameButtonClicked, this);
    startGameButton->Enable(false);
    mainSizer->Add(startGameButton, 0, wxALIGN_CENTER | wxALL, 5);

    // Bind the GUI to the client's update callback
    client->setUpdateCallback([this](const std::string &message) {
        wxThreadEvent *evt = new wxThreadEvent(wxEVT_THREAD, wxID_ANY);
        evt->SetString(message);
        wxQueueEvent(this, evt);
    });

  this->Bind(wxEVT_THREAD, &LobbyFrame::OnServerUpdate, this);
  this->SetSizer(mainSizer);
}

void LobbyFrame::OnReadyButtonClicked(wxCommandEvent &event) { client->sendReady(); }

void LobbyFrame::OnSetAIButtonClicked(wxCommandEvent &event) {
    unsigned int aiCount = aiCountField->GetValue();
    client->sendSetAIPlayer(aiCount);
}

// void LobbyFrame::OnSetAIButtonClicked(wxCommandEvent& event) {
//   unsigned int aiCount = aiCountField->GetValue();
//   client->sendSetAIPlayer(aiCount);
// }

void LobbyFrame::OnServerUpdate(wxThreadEvent &event) {
    // Process high-level directives passed by `Client`
    nlohmann::json messageJson = nlohmann::json::parse(event.GetString().ToStdString());
    std::cout << event.GetString().ToStdString() << "\n";

    auto message = Message::fromJson(messageJson);
    MessageType messageType = message->getMessageType();

    switch (messageType) {
        case MessageType::PLAYER_LIST_UPDATE: {
            playerList->Clear();

  switch (messageType) {
    case MessageType::BRDC_PLAYER_JOINED: {
      playerList->Clear();

            for (const auto &player: client->getPlayerList()) {
                playerList->AppendString(player.name + (player.isReady ? " (Ready)" : ""));

                if (idx == myIndexFromClient) {
                    localIdx = idx;
                }
                ++idx;
            }

            if (localIdx != wxNOT_FOUND) {
                playerList->SetSelection(localIdx); // highlight your own name
            } else {
                playerList->DeselectAll();
            }

            startGameButton->Enable(client->areAllPlayersReady());
            break;
        }
        case MessageType::GAME_START_NOTIFICATION: {
            auto *startMessage = static_cast<GameStartNotificationMessage *>(message.get());
            unsigned numAIPlayers = std::stoi(startMessage->num_AI_Players);
            unsigned numRealPlayers = std::stoi(startMessage->num_Real_Players);

            // Transition to the MainGameFrame
            auto mainGameFrame =
                    new MainGameFrame(L"BRÄNDI DOG Multiplayer Game", client, numAIPlayers, numRealPlayers);

            // Get the current position and open the MainGameFrame at the previous
            // location
            wxPoint currentPos = this->GetPosition();
            mainGameFrame->SetPosition(currentPos);
            mainGameFrame->Show(true);

            this->Close();
            break;
        }
        case MessageType::AI_PLAYERS_UPDATE: {
            auto *aiMessage = static_cast<AIPlayersUpdateMessage *>(message.get());
            int aiCount = static_cast<int>(aiMessage->count);
            std::cout << "Action is AI Players Update" << std::endl;

            wxLogMessage("Computer Player Count updated to: %d", aiCount);

            // Update the SpinCtrl directly (this updates the UI for this client)
            if (aiCountField) {
                aiCountField->SetValue(aiCount);
            }
            break;
        }
        case MessageType::WELCOME:
        case MessageType::SET_NAME:
        case MessageType::SET_AI_PLAYERS:
        case MessageType::READY:
        case MessageType::START_GAME:
        case MessageType::PLAY_CARD:
        case MessageType::DRAW_CARD:
        case MessageType::FOLD:
        case MessageType::GAME_STATE_UPDATE:
            // std::cerr << "Unexpected message type in lobby: "
            //<< static_cast<int>(messageType) << std::endl;
            break;
    }
    case MessageType::BRDC_GAME_START: {
      auto* startMessage = static_cast<GameStartMessage*>(message.get());
      unsigned numPlayers = startMessage->numPlayers;

      // Transition to the MainGameFrame
      auto mainGameFrame =
          new MainGameFrame(L"BRÄNDI DOG Multiplayer Game", client, numPlayers);

      // Get the current position and open the MainGameFrame at the previous
      // location
      wxPoint currentPos = this->GetPosition();
      mainGameFrame->SetPosition(currentPos);
      mainGameFrame->Show(true);

      this->Close();
      break;
    }
    case MessageType::ERROR: {
      auto* errorMsg = static_cast<ErrorMessage*>(message.get());
      std::cerr << "Error in lobby: " << errorMsg->errorMsg << std::endl;
      // Maybe show a dialog to the user
      break;
    }
    case MessageType::HEARTBEAT: {
      // TODO: Optionally handle heartbeat messages if needed
      break;
    }
    // These messages shouldn't appear in the lobby context
    case MessageType::BRDC_GAMESTATE_UPDATE:
    case MessageType::BRDC_PLAYER_FINISHED:
    case MessageType::BRDC_RESULTS:
    case MessageType::BRDC_PLAYER_DISCONNECTED:  // Currently not made for lobby
                                                 // level disconnects
    case MessageType::PRIV_CARDS_DEALT:
    case MessageType::RESP_START_GAME:
    case MessageType::RESP_PLAY_CARD:
    case MessageType::RESP_SKIP_TURN:
    case MessageType::RESP_DISCONNECT:
      std::cerr << "Unexpected game message in lobby: "
                << static_cast<int>(messageType) << std::endl;
      break;
    // Client-to-server messages - should NEVER be received
    case MessageType::REQ_CONNECT:
    case MessageType::REQ_READY:
    case MessageType::REQ_START_GAME:
    case MessageType::REQ_PLAY_CARD:
    case MessageType::REQ_SKIP_TURN:
    case MessageType::REQ_DISCONNECT:
    case MessageType::RESP_CONNECT:
      std::cerr << "Invalid client-to-server message received in lobby: "
                << static_cast<int>(messageType) << std::endl;
      break;
  }
}
