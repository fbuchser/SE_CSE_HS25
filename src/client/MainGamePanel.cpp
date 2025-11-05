#include "MainGamePanel.hpp"

#include <wx/event.h>
#include <iostream>

#include "client/client.hpp"
#include "shared/messages.hpp"

// MainGameFrame - Minimal placeholder version
MainGameFrame::MainGameFrame(const wxString& title, Client* client,
                             const unsigned int numAIPlayers,
                             const unsigned int numRealPlayers)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1000, 700)),
      client(client),
      numPlayers(numAIPlayers + numRealPlayers) {
  
  // Create main panel with white background
  panel = new wxPanel(this, wxID_ANY);
  panel->SetBackgroundColour(*wxWHITE);

  // Create placeholder text for game area
  placeholderText = new wxStaticText(
      panel, wxID_ANY,
      "Brändi Dog - Game Screen\n\n"
      "Coming Soon: Marble board will appear here\n\n"
      "Connection: Active",
      wxPoint(300, 250));
  placeholderText->SetFont(wxFont(18, wxFONTFAMILY_DEFAULT,
                                  wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));

  // Status text at the top
  statusText = new wxStaticText(panel, wxID_ANY, 
                                "Waiting for game to start...",
                                wxPoint(10, 10));
  statusText->SetFont(wxFont(12, wxFONTFAMILY_DEFAULT,
                             wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));

  // Player info text at bottom
  playerInfoText = new wxStaticText(panel, wxID_ANY, 
                                    "Player Info", 
                                    wxPoint(10, 40));

  // Set up message callback for server updates
  client->setUpdateCallback([this](const std::string& message) {
    auto evt = new wxThreadEvent(wxEVT_THREAD, wxID_ANY);
    evt->SetString(message);
    wxQueueEvent(this, evt);
  });

  // Bind event handlers
  this->Bind(wxEVT_THREAD, &MainGameFrame::OnServerUpdate, this);
  this->Bind(wxEVT_SIZE, &MainGameFrame::OnResize, this);
  
  std::cout << "MainGameFrame initialized with " << numPlayers << " players" << std::endl;
}

void MainGameFrame::OnServerUpdate(wxThreadEvent& event) {
  try {
    nlohmann::json messageJson =
        nlohmann::json::parse(event.GetString().ToStdString());

    auto message = Message::fromJson(messageJson);
    
    std::cout << "Received message type: " << static_cast<int>(message->getMessageType()) << std::endl;

    if (message->getMessageType() == MessageType::GAME_STATE_UPDATE) {
      std::cout << "Game state update received" << std::endl;
      
      // TODO: When implementing Brändi Dog:
      // - Deserialize game state
      // - Update board display
      // - Update marble positions
      // - Highlight valid moves if player's turn
      
      UpdateGamestate();
      
      statusText->SetLabel("Game in progress (placeholder)");
    }
    
    // TODO: Handle other message types:
    // - PRIV_CARDS_DEALT: Update player's hand display
    // - BRDC_PLAYER_FINISHED: Show finish notification
    // - BRDC_RESULTS: Transition to results screen
    
  } catch (const std::exception& e) {
    std::cerr << "Error processing server message: " << e.what() << std::endl;
    statusText->SetLabel("Error: " + std::string(e.what()));
  }
}

void MainGameFrame::UpdateGamestate() {
  // TODO: Update Brändi Dog game display
  // - Refresh marble positions on board
  // - Update card display
  // - Highlight current player
  
  std::cout << "Game state updated (placeholder)" << std::endl;
  
  // For now, just update player info
  playerInfoText->SetLabel("Connected - Waiting for game implementation");
  
  // Refresh the panel
  panel->Refresh();
}

void MainGameFrame::UpdatePositions() {
  // TODO: Position Brändi Dog UI elements based on window size
  // - Scale board
  // - Position card display
  // - Position player info
  
  wxSize size = this->GetClientSize();
  
  // Keep status text at top
  statusText->SetPosition(wxPoint(10, 10));
  
  // Center placeholder text
  wxSize placeholderSize = placeholderText->GetSize();
  int centerX = (size.GetWidth() - placeholderSize.GetWidth()) / 2;
  int centerY = (size.GetHeight() - placeholderSize.GetHeight()) / 2;
  placeholderText->SetPosition(wxPoint(centerX, centerY));
  
  // Keep player info near bottom
  int newY = size.GetHeight() - 30;
  playerInfoText->SetPosition(wxPoint(10, newY));
}

void MainGameFrame::OnResize(wxSizeEvent& event) {
  UpdatePositions();
  this->Refresh();
  this->Update();
  event.Skip();
}