#pragma once

#include <wx/wx.h>

#include <map>
#include <string>
#include <vector>

// Forward declarations
class Client;

class MainGameFrame : public wxFrame {
 public:
  MainGameFrame(const wxString& title, Client* client, unsigned int numPlayers);

 private:
  void PlaceIconAlongLine(int playerIndex, int centerX, int centerY,
                          const wxPoint &targetPoint, int iconSize);

  void UpdatePlayerNameLabelsPositions(int iconSize);
  void testing_DebugUserIconPositions();

  wxRect GetBoardRect() const;

  int boardMinX, boardMinY, boardMaxX, boardMaxY;
  int boardWidth, boardHeight;
  double boardScaleFactor;
  // User icons
  wxBitmap yellowUserBitmap;
  wxBitmap redUserBitmap;
  wxBitmap blueUserBitmap;
  wxBitmap greenUserBitmap;

  // Player name labels
  wxStaticText *playerNameLabels[4] = {nullptr};

  // User icon positions
  wxPoint userIconPositions[4];
  
  // Calculate user icon positions based on board size and panel dimensions
  void CalculateUserIconPositions();
  int getSlotForPlayer(int playerIndex);
  std::string getPlayerDisplayName(size_t i) const;

  // Player hand cards
  std::vector<wxStaticBitmap*> playerHandCards;
  void UpdatePlayerHand();
  // void OnHandCardClicked(size_t cardIndex);//1118


  // UI Components
  wxPanel *panel;
  wxStaticText *statusText;
  wxStaticText *playerInfoText;
  wxStaticText *placeholderText;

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
