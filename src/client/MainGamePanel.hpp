#pragma once

#include <map>
#include <string>
#include <vector>
#include <wx/wx.h>

// Forward declarations
class Client;

class MainGameFrame : public wxFrame {
 public:
  MainGameFrame(const wxString& title, Client* client, unsigned int numPlayers);

 private:
  // UI Components
  wxPanel* panel;
  wxStaticText* statusText;
  wxStaticText* playerInfoText;
  wxStaticText* placeholderText;

  // Client reference
  Client* client;
  
  // Game parameters
  unsigned int numPlayers;
  
  // Board data
  std::vector<wxPoint> boardSpots;
  std::map<std::string, std::vector<int>> spotGroups; 
  std::vector<std::vector<int>> playerMarbles;
  
  // Plot a function
  void OnPaint(wxPaintEvent& event);
  void DrawBoard(wxDC& dc);
  void DrawMarbles(wxDC& dc);
  void InitializeBoardData();

    // Client reference
    Client *client;

    // Game parameters
    unsigned int numPlayers;

    // Board data
    std::vector<wxPoint> boardSpots;
    std::map<std::string, std::vector<int>> spotGroups;
    std::vector<std::vector<int>> playerMarbles;

    // Plot a function
    void OnPaint(wxPaintEvent &event);
    void DrawBoard(wxDC &dc);
    void DrawMarbles(wxDC &dc);
    void InitializeBoardData();

    // Event handlers
    void OnServerUpdate(wxThreadEvent &event);
    void OnResize(wxSizeEvent &event);
    void OnCardSelected(int cardIndex);
    void OnMarbleClicked(wxMouseEvent &event);

    // Helper methods
    void UpdateGamestate();
    void UpdatePositions();
    bool isPlayerTurn() const;
    void warnPlayerTurnOrder();
};
