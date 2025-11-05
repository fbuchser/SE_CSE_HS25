#pragma once

#include <wx/wx.h>

// Forward declarations
class Client;

class MainGameFrame : public wxFrame {
 public:
  MainGameFrame(const wxString& title, Client* client,
                unsigned int numAIPlayers, unsigned int numRealPlayers);

 private:
  // UI Components
  wxPanel* panel;
  wxStaticText* statusText;
  wxStaticText* playerInfoText;
  wxStaticText* placeholderText;
  
  // Client reference
  Client* client;
  
  // Game parameters (stored but not used yet)
  unsigned int numPlayers;

  // Event handlers
  void OnServerUpdate(wxThreadEvent& event);
  void OnResize(wxSizeEvent& event);

  // Helper methods
  void UpdateGamestate();
  void UpdatePositions();
  
  // TODO: Add Brändi Dog game methods here when implementing
  // void OnMarbleClicked(wxMouseEvent& event);
  // void OnPositionClicked(wxMouseEvent& event);
  // void OnCardSelected(int cardIndex);
};