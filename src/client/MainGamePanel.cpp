#include "MainGamePanel.hpp"

#include <wx/event.h>

#include <cmath>
#include <iostream>
#include <set>

#include "client/client.hpp"
#include "shared/messages.hpp"

// MainGameFrame
MainGameFrame::MainGameFrame(const wxString &title, Client *client,
                             const unsigned int numPlayers)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1200, 900)),
      client(client),
      numPlayers(numPlayers) {
  // Create main panel with white background
  panel = new wxPanel(this, wxID_ANY);
  panel->SetBackgroundColour(*wxWHITE);

  // Load player icons
  yellowUserBitmap =
      wxBitmap("../assets/user_icons/yellow_user.png", wxBITMAP_TYPE_PNG);
  redUserBitmap =
      wxBitmap("../assets/user_icons/red_user.png", wxBITMAP_TYPE_PNG);
  blueUserBitmap =
      wxBitmap("../assets/user_icons/blue_user.png", wxBITMAP_TYPE_PNG);
  greenUserBitmap =
      wxBitmap("../assets/user_icons/green_user.png", wxBITMAP_TYPE_PNG);

  InitializeBoardData();

  // Initialize move controller and bind UI callbacks
  moveController = std::make_unique<MovePhaseController>(
      client, static_cast<size_t>(client->getPlayerIndex()));
  moveController->statusCallback = [this](const std::string &s) {
    if (statusText) statusText->SetLabel(s);
  };
  moveController->selectionChangedCallback = [this]() {
    // cause UI highlight/refresh when selection changes
    if (panel) panel->Refresh();
  };

  //
  playerMarbles.resize(numPlayers);
  for (unsigned int i = 0; i < numPlayers; i++) {
    playerMarbles[i].resize(4, -1);
  }

  // // Status text at the top
  // statusText = new wxStaticText(panel, wxID_ANY, "Waiting for game to
  // start...",
  //                               wxPoint(10, 10));
  // statusText->SetFont(wxFont(12, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL,
  //                            wxFONTWEIGHT_NORMAL));

  // Initialize player marbles
  playerMarbles.resize(numPlayers);
  for (unsigned int i = 0; i < numPlayers; i++) {
    playerMarbles[i].resize(4, -1);
  }

  // Status text at the top
  statusText = new wxStaticText(panel, wxID_ANY, "Waiting for game to start...",
                                wxPoint(10, 10));
  statusText->SetFont(wxFont(12, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL,
                             wxFONTWEIGHT_NORMAL));

  // Player info text at bottom
  playerInfoText =
      new wxStaticText(panel, wxID_ANY, "Player Info", wxPoint(10, 40));

  // Create placeholder text (will be hidden when game board is drawn)
  placeholderText = new wxStaticText(
      panel, wxID_ANY, "Brändi Dog - Game Screen", wxPoint(300, 250));
  placeholderText->SetFont(
      wxFont(18, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));

  // Initialize player name labels (only for existing players)
  for (int i = 0; i < (int)numPlayers && i < 4; i++) {
    std::string name = getPlayerDisplayName(i);
    wxString playerName = wxString::FromUTF8(name.c_str());

    if (i == client->getPlayerIndex()) {
      playerName += " (You)";
    }

    playerNameLabels[i] =
        new wxStaticText(panel, wxID_ANY, playerName, wxDefaultPosition);
    playerNameLabels[i]->SetForegroundColour(wxColour(0, 0, 0));  // Black text
    playerNameLabels[i]->SetFont(wxFont(10, wxFONTFAMILY_DEFAULT,
                                        wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
  }

  // Calculate initial positions for user icons
  CalculateUserIconPositions();

  panel->Bind(wxEVT_PAINT, &MainGameFrame::OnPaint, this);
  panel->Bind(wxEVT_LEFT_DOWN, &MainGameFrame::OnMarbleClicked, this);

  // Set up message callback for server updates
  client->setUpdateCallback([this](const std::string &message) {
    auto evt = new wxThreadEvent(wxEVT_THREAD, wxID_ANY);
    evt->SetString(message);
    wxQueueEvent(this, evt);
  });

  // Bind event handlers
  this->Bind(wxEVT_THREAD, &MainGameFrame::OnServerUpdate, this);
  this->Bind(wxEVT_SIZE, &MainGameFrame::OnResize, this);

  std::cout << "MainGameFrame initialized with " << numPlayers << " players"
            << std::endl;

  UpdateGamestate();
}

wxRect MainGameFrame::GetBoardRect() const {
  int minX = INT_MAX, minY = INT_MAX, maxX = 0, maxY = 0;
  for (const auto &point : boardSpots) {
    minX = std::min(minX, point.x);
    minY = std::min(minY, point.y);
    maxX = std::max(maxX, point.x);
    maxY = std::max(maxY, point.y);
  }
  return wxRect(minX, minY, maxX - minX, maxY - minY);
}

void MainGameFrame::InitializeBoardData() {
  // Initialize all points on the board
  std::vector<wxPoint> points = {
      // anti-clockwise
      wxPoint(179, 749), wxPoint(212, 716),
      wxPoint(245, 683), wxPoint(278, 650),  // 0,1,2,3
      wxPoint(311, 617), wxPoint(355, 631),
      wxPoint(403, 635), wxPoint(447, 631),  // 4,5,6,7
      wxPoint(490, 618), wxPoint(523, 651),
      wxPoint(556, 684), wxPoint(589, 717),  // 8,9,10,11
      wxPoint(622, 750), wxPoint(659, 724),
      wxPoint(693, 694), wxPoint(724, 660),  // 12,13,14,15
      wxPoint(750, 623), wxPoint(717, 590),
      wxPoint(684, 557), wxPoint(651, 524),  // 16,17,18,19
      wxPoint(618, 491), wxPoint(632, 446),
      wxPoint(636, 400), wxPoint(632, 355),  // 20,21,22,23
      wxPoint(618, 311), wxPoint(651, 278),
      wxPoint(684, 245), wxPoint(717, 212),  // 24,25,26,27
      wxPoint(750, 179), wxPoint(724, 143),
      wxPoint(694, 109), wxPoint(660, 79),  // 28,29,30,31
      wxPoint(624, 52),  wxPoint(591, 85),
      wxPoint(558, 118), wxPoint(525, 151),  // 32,33,34,35
      wxPoint(492, 184), wxPoint(444, 170),
      wxPoint(401, 166), wxPoint(355, 171),  // 36,37,38,39
      wxPoint(312, 184), wxPoint(279, 151),
      wxPoint(246, 118), wxPoint(213, 85),  // 40,41,42,43
      wxPoint(180, 52),  wxPoint(143, 78),
      wxPoint(109, 110), wxPoint(78, 144),  // 44,45,46,47
      wxPoint(52, 181),  wxPoint(85, 214),
      wxPoint(118, 247), wxPoint(151, 280),  // 48,49,50,51
      wxPoint(184, 313), wxPoint(171, 357),
      wxPoint(167, 404), wxPoint(172, 449),  // 52,53,54,55
      wxPoint(185, 491), wxPoint(152, 524),
      wxPoint(119, 557), wxPoint(86, 590),  // 56,57,58,59
      wxPoint(53, 623),  wxPoint(79, 660),
      wxPoint(109, 693), wxPoint(143, 724),  // 60,61,62,63
      wxPoint(261, 749), wxPoint(306, 749),
      wxPoint(351, 749), wxPoint(396, 749),  // blue home: 64, 65, 66, 67
      wxPoint(173, 675), wxPoint(169, 629),
      wxPoint(202, 596), wxPoint(235, 563),  // blue finish: 68, 69, 70, 71
      wxPoint(750, 541), wxPoint(750, 496),
      wxPoint(750, 451), wxPoint(750, 406),  // green home: 72, 73, 74, 75
      wxPoint(677, 629), wxPoint(630, 633),
      wxPoint(597, 600), wxPoint(564, 567),  // green finish: 76, 77, 78, 79
      wxPoint(542, 52),  wxPoint(497, 52),
      wxPoint(452, 52),  wxPoint(407, 52),  // red home: 80, 81, 82, 83
      wxPoint(629, 122), wxPoint(633, 169),
      wxPoint(600, 202), wxPoint(567, 235),  // red finish: 84, 85, 86, 87
      wxPoint(52, 263),  wxPoint(52, 308),
      wxPoint(52, 353),  wxPoint(52, 398),  // yellow home: 88, 89, 90, 91
      wxPoint(124, 175), wxPoint(171, 171),
      wxPoint(204, 204), wxPoint(237, 237),  // yellow finish: 92, 93, 94, 95
  };

  wxSize panelSize = panel->GetSize();
  boardMinX = 1000, boardMinY = 1000, boardMaxX = 0, boardMaxY = 0;
  for (const wxPoint &p : points) {
    boardMinX = std::min(boardMinX, p.x);
    boardMinY = std::min(boardMinY, p.y);
    boardMaxX = std::max(boardMaxX, p.x);
    boardMaxY = std::max(boardMaxY, p.y);
  }

  boardWidth = boardMaxX - boardMinX + 50;
  boardHeight = boardMaxY - boardMinY + 50;
  boardScaleFactor = 1.0;
  if (boardWidth > panelSize.GetWidth() * 0.7 ||
      boardHeight > panelSize.GetHeight() * 0.6) {
    double scaleX = (panelSize.GetWidth() * 0.7) / boardWidth;
    double scaleY = (panelSize.GetHeight() * 0.6) / boardHeight;
    boardScaleFactor = std::min(scaleX, scaleY);
  }  // 1118

  // Scale points based on panel size
  for (wxPoint &p : points) {
    p.x = static_cast<int>((p.x - boardMinX) * boardScaleFactor);
    p.y = static_cast<int>((p.y - boardMinY) * boardScaleFactor);
  }

  // Center the board on the panel
  int offsetX = (panelSize.GetWidth() - boardWidth * boardScaleFactor) / 2;
  int offsetY = (panelSize.GetHeight() - boardHeight * boardScaleFactor) / 4;
  for (wxPoint &p : points) {
    p.x += offsetX;
    p.y += offsetY;
  }

  boardSpots = points;

  int cwSteps =
      (4 - client->getPlayerIndex()) % 4;  // how many 90° clockwise steps

  // math coords: (0,0) at center
  // wx coords:   (0,0) at top left corner

  if (cwSteps != 0) {  // player 0: no rotation
    wxRect rect = GetBoardRect();
    double cx = rect.GetX() + rect.GetWidth() / 2.0;
    double cy = rect.GetY() + rect.GetHeight() / 2.0;

    for (wxPoint &p : boardSpots) {
      double dx = p.x - cx;
      double dy = p.y - cy;
      double rx = dx, ry = dy;

      switch (cwSteps) {
        case 1:  // player 3: 90° clockwise in math coords -> 3*90° clockwise in
                 // wx coords
          rx = dy;
          ry = -dx;
          break;
        case 2:  // player 2: 2*90° CW in MC -> 2*90° CW in WXC
          rx = -dx;
          ry = -dy;
          break;
        case 3:  // player 1: 3*90° CW in MC -> 90° CW in WXC
          rx = -dy;
          ry = dx;
          break;
      }

      p.x = static_cast<int>(std::round(cx + rx));
      p.y = static_cast<int>(std::round(cy + ry));
    }
  }

  // Define spot groups for different areas on the board
  spotGroups["blue_start"] = {0};
  spotGroups["blue_home"] = {64, 65, 66, 67};
  spotGroups["blue_finish"] = {68, 69, 70, 71};
  spotGroups["green_start"] = {16};
  spotGroups["green_home"] = {72, 73, 74, 75};
  spotGroups["green_finish"] = {76, 77, 78, 79};
  spotGroups["red_start"] = {32};
  spotGroups["red_home"] = {80, 81, 82, 83};
  spotGroups["red_finish"] = {84, 85, 86, 87};
  spotGroups["yellow_start"] = {48};
  spotGroups["yellow_home"] = {88, 89, 90, 91};
  spotGroups["yellow_finish"] = {92, 93, 94, 95};
  spotGroups["track"] = {1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12,
                         13, 14, 15, 17, 18, 19, 20, 21, 22, 23, 24, 25,
                         26, 27, 28, 29, 30, 31, 33, 34, 35, 36, 37, 38,
                         39, 40, 41, 42, 43, 44, 45, 46, 47, 49, 50, 51,
                         52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63};
}
wxPoint MainGameFrame::getGroupCenter(const std::vector<int> &indices) const {
  double sumX = 0, sumY = 0;
  int count = 0;

  for (int idx : indices) {
    if (idx >= 0 && idx < (int)boardSpots.size()) {
      sumX += boardSpots[idx].x;
      sumY += boardSpots[idx].y;
      count++;
    }
  }

  if (count == 0) return wxPoint(0, 0);

  return wxPoint((int)(sumX / count), (int)(sumY / count));
}

int MainGameFrame::determineSlotFromPosition(const wxPoint &center,
                                             const wxPoint &p) const {
  int dx = p.x - center.x;
  int dy = p.y - center.y;

  if (dx < 0 && dy > 0) return 0;  // bottom-left
  if (dx > 0 && dy > 0) return 1;  // bottom-right
  if (dx > 0 && dy < 0) return 2;  // top-right
  return 3;                        // top-left
}

int MainGameFrame::getRotatedSlotForPlayer(int playerIndex) const {
  wxRect rect = GetBoardRect();
  wxPoint center(rect.GetX() + rect.GetWidth() / 2,
                 rect.GetY() + rect.GetHeight() / 2);

  std::string group;

  switch (playerIndex) {
    case 0:
      group = "blue_home";
      break;
    case 1:
      group = "green_home";
      break;
    case 2:
      group = "red_home";
      break;
    case 3:
      group = "yellow_home";
      break;
    default:
      return 0;
  }

  wxPoint pos = getGroupCenter(spotGroups.at(group));

  return determineSlotFromPosition(center, pos);
}

void MainGameFrame::CalculateUserIconPositions() {
  wxRect rect = GetBoardRect();
  int centerX = rect.GetX() + rect.GetWidth() / 2;
  int centerY = rect.GetY() + rect.GetHeight() / 2;

  int boardSize = std::max(rect.GetWidth(), rect.GetHeight());
  int iconSize = std::max(30, std::min(boardSize / 8, 80));

  for (int i = 0; i < (int)numPlayers && i < 4; ++i) {
    // Get this player's ACTUAL slot after board rotation
    int slot = getRotatedSlotForPlayer(i);

    // Home group for this player
    std::string groupName;

    switch (i) {
      case 0:
        groupName = "blue_home";
        break;
      case 1:
        groupName = "green_home";
        break;
      case 2:
        groupName = "red_home";
        break;
      case 3:
        groupName = "yellow_home";
        break;
    }

    // Compute the average home-field coordinate
    wxPoint target = getGroupCenter(spotGroups[groupName]);

    // Place the icon along the radial line using that slot
    PlaceIconAlongLine(i, slot, centerX, centerY, target, iconSize);
  }

  /* auto placeForGroup = [&](int playerIndex, const std::string &groupName) {
    auto it = spotGroups.find(groupName);
    if (it == spotGroups.end() || it->second.empty()) return;

    // compute center of mass of a home group
    double sumX = 0.0, sumY = 0.0;
    int count = 0;

    for (int idx : it->second) {
      if (idx < 0 || idx >= static_cast<int>(boardSpots.size())) continue;
      sumX += boardSpots[idx].x;
      sumY += boardSpots[idx].y;
      ++count;
    }
    if (count == 0) return;

    wxPoint target(static_cast<int>(std::round(sumX / count)),
  static_cast<int>(std::round(sumY / count)));

    PlaceIconAlongLine(playerIndex, centerX, centerY, target, iconSize);
  };

  // Map players to their home groups (colors)
  for (int i = 0; i < static_cast<int>(numPlayers) && i < 4; ++i) {
    switch (i) {
      case 0:
        placeForGroup(0, "blue_home");
        break;
      case 1:
        placeForGroup(1, "green_home");
        break;
      case 2:
        placeForGroup(2, "red_home");
        break;
      case 3:
        placeForGroup(3, "yellow_home");
        break;
    }
  } */

  UpdatePlayerNameLabelsPositions(iconSize);
}  // 1113

// place along line from center to target point
void MainGameFrame::PlaceIconAlongLine(int playerIndex, int slot, int centerX,
                                       int centerY, const wxPoint &targetPoint,
                                       int iconSize) {
  // center: center of the board
  // targetPoint: center of the player's home fields
  // dir: A vector from board center to the target
  //      (that tells you in which direction (from the center) that corner of
  //      the board is)
  float dirX = targetPoint.x - centerX;
  float dirY = targetPoint.y - centerY;

  // distance from the center to the target
  float length = std::sqrt(dirX * dirX + dirY * dirY);
  if (length == 0.0f) {
    // fallback, shouldn't really happen
    userIconPositions[playerIndex] = wxPoint(centerX, centerY);
    return;
  }

  // Unit direction from center -> home corner
  dirX /= length;
  dirY /= length;

  // Adjust factor to position the icon outside the board
  float distance = length * 1.1f;

  // Base position along the radial line
  float baseX = centerX + dirX * distance - iconSize / 2.0f;
  float baseY = centerY + dirY * distance - iconSize / 2.0f;

  // Per-slot offsets in screen pixels
  // WX coords:   (0,0) at top left corner
  //              +X = right, +Y = down
  int offsetX = 0;
  int offsetY = 0;

  /* switch (slot) {
    case 0:            // lower-left (your own POV seat)
      offsetX = -250;  // left
      offsetY = 20;    // down
      break;
    case 1:           // lower-right
      offsetX = 20;   // right
      offsetY = 250;  // down
      break;
    case 2:           // upper-right
      offsetX = 250;  // right
      offsetY = -20;  // up
      break;
    case 3:            // upper-left
      offsetX = -20;   // left
      offsetY = -250;  // up
      break;
  } */

  switch (slot) {
    case 0:            // bottom-left (your own POV seat)
      offsetX = -235;  // left
      offsetY = 0;     // down
      break;
    case 1:           // bottom-right
      offsetX = 10;   // right
      offsetY = 195;  // down
      break;
    case 2:           // top-right
      offsetX = 210;  // right
      offsetY = -15;  // up
      break;
    case 3:            // top-left
      offsetX = -40;   // left
      offsetY = -210;  // up
      break;
  }

  userIconPositions[playerIndex] =
      wxPoint(static_cast<int>(std::round(baseX + offsetX)),
              static_cast<int>(std::round(baseY + offsetY)));
}

void MainGameFrame::testing_DebugUserIconPositions() {
  std::cout << "--testing user position--" << std::endl;
  for (int i = 0; i < 4; ++i) {
    std::cout << "player " << i << " position: x=" << userIconPositions[i].x
              << ", y=" << userIconPositions[i].y << std::endl;
  }
}

void MainGameFrame::UpdatePlayerNameLabelsPositions(int iconSize) {
  for (int player = 0; player < (int)numPlayers && player < 4; ++player) {
    if (!playerNameLabels[player]) continue;

    // iconPos: top-left of icon
    const wxPoint &iconPos = userIconPositions[player];

    // Get the label size to center it under the icon
    wxSize labelSize = playerNameLabels[player]->GetSize();

    // Center horizontally: icon center minus half label width
    int labelX = iconPos.x + (iconSize - labelSize.GetWidth()) / 2 + 5;

    // Place just below the icon (tweak "+ 10" to move closer/further)
    int labelY = iconPos.y + iconSize + 20;

    playerNameLabels[player]->SetPosition(wxPoint(labelX, labelY));
    playerNameLabels[player]->Show();  // ensure visible
  }

  // Hide any leftover labels for non-existing players
  for (int player = numPlayers; player < 4; ++player) {
    if (playerNameLabels[player]) {
      playerNameLabels[player]->Hide();
    }
  }
}  // 1113

void MainGameFrame::OnPaint(wxPaintEvent &event) {
  wxPaintDC dc(panel);
  DrawBoard(dc);
  DrawMarbles(dc);
}

void MainGameFrame::DrawBoard(wxDC &dc) {
  // paint background
  dc.SetBrush(wxBrush(wxColour(240, 212, 175)));
  dc.SetPen(wxPen(wxColour(240, 212, 175), 0));
  dc.DrawRectangle(0, 0, panel->GetSize().GetWidth(),
                   panel->GetSize().GetHeight());

  // define colors for different areas
  std::map<std::string, wxColour> colorMap = {
      {"yellow_home", wxColour(239, 189, 56)},
      {"yellow_finish", wxColour(239, 189, 56)},
      {"yellow_start", wxColour(239, 189, 56)},
      {"red_home", wxColour(204, 58, 49)},
      {"red_finish", wxColour(204, 58, 49)},
      {"red_start", wxColour(204, 58, 49)},
      {"green_home", wxColour(26, 89, 32)},
      {"green_finish", wxColour(26, 89, 32)},
      {"green_start", wxColour(26, 89, 32)},
      {"blue_home", wxColour(65, 86, 183)},
      {"blue_finish", wxColour(65, 86, 183)},
      {"blue_start", wxColour(65, 86, 183)},
      {"track", wxColour(182, 153, 113)}};

  // draw spots
  for (const auto &group : spotGroups) {
    const std::string &name = group.first;
    const wxColour color = colorMap[name];

    const bool isFinish = name.find("finish") != std::string::npos;
    const bool isStart = name.find("start") != std::string::npos;
    const bool isHome = name.find("home") != std::string::npos;
    const bool isTrack = name == "track";

    for (int idx : group.second) {
      if (idx >= static_cast<int>(boardSpots.size())) continue;

      if (isFinish || isStart) {
        // Outline only in the group's color
        dc.SetBrush(
            wxBrush(wxColour(182, 153, 113)));  // or wxTRANSPARENT_BRUSH
        dc.SetPen(wxPen(color, 4));
      } else if (isHome) {
        // Filled with the group's color
        dc.SetBrush(wxBrush(color));  // filled with color
        dc.SetPen(wxPen(color, 1));
      } else if (isTrack) {
        dc.SetBrush(wxBrush(wxColour(182, 153, 113)));
        dc.SetPen(wxPen(wxColour(182, 153, 113), 1));
      } else {
        // Fallback (filled)
        dc.SetBrush(wxBrush(color));
      }

      dc.DrawCircle(boardSpots[idx], 12);
    }
  }

  int boardSize = std::max(boardWidth, boardHeight);
  int iconSize = boardSize / 8;
  iconSize = std::max(30, std::min(iconSize, 80));

  wxImage blueImg = blueUserBitmap.ConvertToImage().Rescale(
      iconSize, iconSize, wxIMAGE_QUALITY_HIGH);
  wxImage greenImg = greenUserBitmap.ConvertToImage().Rescale(
      iconSize, iconSize, wxIMAGE_QUALITY_HIGH);
  wxImage redImg = redUserBitmap.ConvertToImage().Rescale(iconSize, iconSize,
                                                          wxIMAGE_QUALITY_HIGH);
  wxImage yellowImg = yellowUserBitmap.ConvertToImage().Rescale(
      iconSize, iconSize, wxIMAGE_QUALITY_HIGH);

  wxBitmap playerBitmaps[4];
  playerBitmaps[0] = wxBitmap(blueImg);    // player 0
  playerBitmaps[1] = wxBitmap(greenImg);   // player 1
  playerBitmaps[2] = wxBitmap(redImg);     // player 2
  playerBitmaps[3] = wxBitmap(yellowImg);  // player 3

  for (int player = 0; player < (int)numPlayers && player < 4; ++player) {
    const wxPoint &pos = userIconPositions[player];
    dc.DrawBitmap(playerBitmaps[player], pos.x, pos.y, true);
  }

  // testing_DebugUserIconPositions();
}

// int MainGameFrame::getSlotForPlayer(int playerIndex) {
//   static const int cycle[4] = {0, 2, 1, 3};  // global seating order

//   int self = client->getPlayerIndex();  // this client's own player index

//   // Find where "self" appears in the canonical cycle
//   int selfPos = 0;
//   for (int i = 0; i < 4; ++i) {
//     if (cycle[i] == self) {
//       selfPos = i;
//       break;
//     }
//   }

//   // Now rotate the cycle so that 'self' becomes slot 0
//   // cycle[(selfPos + slot) % 4] corresponds to slot 0..3
//   for (int slot = 0; slot < 4; ++slot) {
//     int indexInCycle = (selfPos + slot) % 4;
//     if (cycle[indexInCycle] == playerIndex) {
//       return slot;  // return 0..3
//     }
//   }

//   return 0;  // fallback (should not happen)
// }???

std::string MainGameFrame::getPlayerDisplayName(size_t i) const {
  // Get the latest player list from the client
  auto players = client->getPlayerList();

  if (i < players.size() && !players[i].name.empty()) {
    return players[i].name;
  }

  // Fallback if we don't have a name yet
  return "Player " + std::to_string(i + 1);
}

void MainGameFrame::DrawMarbles(wxDC &dc) {
  // define colors for players (index -> color)
  const wxColour playerMarbleColors[4] = {
      wxColour(255, 0, 0),    // red (player 0)
      wxColour(0, 0, 255),    // blue (player 1)
      wxColour(255, 255, 0),  // yellow (player 2)
      wxColour(0, 180, 0)     // green (player 3)
  };

  // Map: board spot index -> occupants (playerID, marbleIdx)
  std::map<int, std::vector<std::pair<int, int>>> spotOccupants;
  for (int p = 0; p < static_cast<int>(playerMarbles.size()); ++p) {
    for (int m = 0; m < static_cast<int>(playerMarbles[p].size()); ++m) {
      int spot = playerMarbles[p][m];
      if (spot >= 0 && spot < static_cast<int>(boardSpots.size())) {
        spotOccupants[spot].push_back({p, m});
      }
    }
  }

  // Ask controller if there's a currently selected marble (for highlight)
  std::optional<BraendiDog::MarbleIdentifier> sel;
  if (moveController) sel = moveController->getSelectedMarble();

  // Marble drawing parameters
  const int marbleRadius = 10;
  const int gap = 4;

  // Draw marbles for each occupied spot
  for (const auto &entry : spotOccupants) {
    int spotIdx = entry.first;
    wxPoint center = boardSpots[spotIdx];

    const auto &occupants = entry.second;
    int count = static_cast<int>(occupants.size());

    // Spread marbles horizontally around the spot's center
    int totalWidth = count * (marbleRadius * 2 + gap) - gap;
    int startX = center.x - (totalWidth / 2) + marbleRadius;
    int y = center.y - marbleRadius;  // center vertically

    for (int i = 0; i < count; ++i) {
      int player = occupants[i].first;
      int midx = occupants[i].second;

      // Draw marble (filled circle)
      dc.SetPen(wxPen(wxColour(30, 30, 30), 1));
      dc.SetBrush(wxBrush(playerMarbleColors[player % 4]));
      dc.DrawCircle(center, marbleRadius);
      // Draw marble index inside circle
      // dc.SetTextForeground(wxColour(0, 0, 0));
      // dc.SetFont(wxFont(8, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL,
      // wxFONTWEIGHT_BOLD)); dc.DrawText(std::to_string(midx + 1), dp.x - 5,
      // dp.y - 6);

      // If this marble is selected, draw a highlighted ring around it
      // if (sel.has_value() && sel->playerID == static_cast<size_t>(player) &&
      //     sel->marbleIdx == static_cast<size_t>(midx)) {
      //   dc.SetPen(wxPen(wxColour(255, 255, 255), 3));
      //   dc.SetBrush(*wxTRANSPARENT_BRUSH);
      //   dc.DrawCircle(dp, marbleRadius + 3);
      // }
    }
  }

  // Optional: draw marbles that are in 'home' or 'finish' (not tracked via
  // boardSpots) If you later store positions for home/finish in playerMarbles
  // (e.g. specific indices or a separate mapping), you can expand this function
  // to draw them near the appropriate spotGroups positions. For now we display
  // only marbles that are on the track.
}
// void MainGameFrame::UpdatePlayerHand() {
//   for (auto card : playerHandCards) {
//     card->Destroy();
//   }
//   playerHandCards.clear();

//   // Replace the test vector with the last-known currentHand if available
//   std::vector<int> handCards;
//   if (!currentHand.empty()) {
//     for (auto v : currentHand) handCards.push_back(static_cast<int>(v));
//   } else {
//     // Fallback for testing while server integration is in progress:
//     handCards = {1, 5, 32, 33, 45, 53};
//     // also cache this as currentHand for consistency
//     currentHand.clear();
//     for (auto v : handCards) currentHand.push_back(static_cast<size_t>(v));
//   }

//   // also inform controller about the hand
//   if (moveController) moveController->setPlayerHand(currentHand);

//   wxSize size = panel->GetSize();
//   int playerCardWidth = 80;
//   int playerCardHeight = 120;
//   int numPlayerCards = handCards.size();
//   int spacing = 20;

//   int availableWidth = size.GetWidth();
//   int totalPlayerWidth =
//       numPlayerCards * playerCardWidth + (numPlayerCards - 1) * spacing;

//   // // in case of too many cards->overlap display
//   // if (totalPlayerWidth > availableWidth) {
//   //     spacing = -playerCardWidth / 2;
//   // }

//   int startX = (availableWidth - (numPlayerCards * playerCardWidth +
//                                   (numPlayerCards - 1) * spacing)) /
//                2;
//   int bottomMargin = 40;

//   // create card images
//   for (size_t i = 0; i < handCards.size(); i++) {
//     wxString imagePath =
//         wxString::Format("../assets/cards/Poker_%d.png", handCards[i]);
//     wxBitmap bitmap(imagePath, wxBITMAP_TYPE_ANY);

//     if (!bitmap.IsOk()) {
//       std::cout << "Failed to load card image: " << imagePath << std::endl;
//       continue;
//     }
//     int origWidth = bitmap.GetWidth();
//     int origHeight = bitmap.GetHeight();

//     // convert the image into desired size
//     if (origWidth > 0 && origHeight > 0) {
//       wxImage img = bitmap.ConvertToImage();
//       img.Rescale(playerCardWidth, playerCardHeight, wxIMAGE_QUALITY_HIGH);
//       bitmap = wxBitmap(img);
//     }

//     int xPos = startX + i * (playerCardWidth + spacing);
//     int yPos = size.GetHeight() - playerCardHeight - bottomMargin;

//     auto image =
//         new wxStaticBitmap(panel, wxID_ANY, bitmap, wxPoint(xPos, yPos),
//                            wxSize(playerCardWidth, playerCardHeight));

//     // // bind click event
//     image->Bind(wxEVT_LEFT_DOWN, [this, i](wxMouseEvent& event) {
//          OnHandCardClicked(i);
//     });

//     playerHandCards.push_back(image);
//   }

//   panel->Refresh();
// }  // 1118
void MainGameFrame::UpdatePlayerHand() {
  // clear existing cards
  for (auto card : playerHandCards) {
    card->Destroy();
  }
  playerHandCards.clear();

  wxSize size = panel->GetSize();
  int playerCardWidth = 80;
  int playerCardHeight = 120;
  int numPlayerCards = currentHandIndices.size();
  int spacing = 20;

  int availableWidth = size.GetWidth();
  int totalPlayerWidth =
      numPlayerCards * playerCardWidth + (numPlayerCards - 1) * spacing;

  int startX = (availableWidth - (numPlayerCards * playerCardWidth +
                                  (numPlayerCards - 1) * spacing)) /
               2;
  int bottomMargin = 40;

  // create card images
  for (size_t i = 0; i < currentHandIndices.size(); i++) {
    size_t imageIndex = getCardImageIndex(currentHandIndices[i]);
    wxString imagePath =
        wxString::Format("../assets/cards/Poker_%zu.png", imageIndex);

    wxBitmap bitmap(imagePath, wxBITMAP_TYPE_ANY);
    if (!bitmap.IsOk()) {
      std::cout << "Failed to load card image: " << imagePath << std::endl;
      continue;
    }
    int origWidth = bitmap.GetWidth();
    int origHeight = bitmap.GetHeight();

    // convert the image into desired size
    if (origWidth > 0 && origHeight > 0) {
      wxImage img = bitmap.ConvertToImage();
      img.Rescale(playerCardWidth, playerCardHeight, wxIMAGE_QUALITY_HIGH);
      bitmap = wxBitmap(img);
    }

    // wxImage img = bitmap.ConvertToImage();
    // img.Rescale(playerCardWidth, playerCardHeight, wxIMAGE_QUALITY_HIGH);
    // bitmap = wxBitmap(img);

    int xPos = startX + i * (playerCardWidth + spacing);
    int yPos = size.GetHeight() - playerCardHeight - bottomMargin;

    auto image =
        new wxStaticBitmap(panel, wxID_ANY, bitmap, wxPoint(xPos, yPos),
                           wxSize(playerCardWidth, playerCardHeight));

    // bind click event
    image->Bind(wxEVT_LEFT_DOWN,
                [this, i](wxMouseEvent &event) { OnHandCardClicked(i); });

    playerHandCards.push_back(image);
  }

  panel->Refresh();
}

void MainGameFrame::OnMarbleClicked(wxMouseEvent &event) {
  if (!isPlayerTurn()) {
    warnPlayerTurnOrder();
    return;
  }

  wxPoint clickPos = event.GetPosition();

  for (size_t i = 0; i < boardSpots.size(); i++) {
    wxPoint pos = boardSpots[i];

    double distance = std::sqrt(std::pow(clickPos.x - pos.x, 2) +
                                std::pow(clickPos.y - pos.y, 2));

    if (distance <= 12) {
      std::cout << "Spot clicked: " << i << std::endl;

      // TODO: Handle spot click based on game rules
      if (moveController) {
        moveController->onBoardSpotClicked(static_cast<int>(i));
      } else {
        // fallback behaviour (old logic or warn)
        // TODO: existing logic...
      }
      break;
    }
  }

  event.Skip();
}

void MainGameFrame::OnServerUpdate(wxThreadEvent &event) {
  try {
    nlohmann::json messageJson =
        nlohmann::json::parse(event.GetString().ToStdString());

    auto message = Message::fromJson(messageJson);

    std::cout << "Received message type: "
              << static_cast<int>(message->getMessageType()) << std::endl;

    if (message->getMessageType() == MessageType::BRDC_GAMESTATE_UPDATE) {
      auto *gsMsg = static_cast<GameStateUpdateMessage *>(message.get());
      const BraendiDog::GameState &gs = gsMsg->gameState;

      // update playerMarbles from game state
      const auto &players = gs.getPlayers();
      playerMarbles.clear();
      playerMarbles.resize(players.size(), std::vector<int>(4, -1));

      for (size_t p = 0; p < players.size(); ++p) {
        if (!players[p].has_value()) continue;
        const auto &pl = players[p].value();
        for (size_t m = 0; m < 4; ++m) {
          const auto &pos = pl.getMarbles()[m];
          if (pos.boardLocation == BraendiDog::BoardLocation::TRACK) {
            playerMarbles[p][m] = static_cast<int>(pos.index);
          } else {
            playerMarbles[p][m] = -1;
          }
        }
      }

      // inform controller
      if (moveController) {
        moveController->setPlayerMarbles(playerMarbles);
        bool myTurn = (gs.getCurrentPlayer() ==
                       static_cast<size_t>(client->getPlayerIndex()));
        moveController->setMyTurn(myTurn);
      }

      UpdateGamestate();
      // status text will be set by controller via the callback
    } else if (message->getMessageType() == MessageType::PRIV_CARDS_DEALT) {
      auto *dealt = static_cast<CardsDealtMessage *>(message.get());
      if (dealt->getPlayerId() ==
          static_cast<size_t>(client->getPlayerIndex())) {
        currentHandIndices = dealt->cards;

        if (moveController) {
          moveController->setPlayerHand(currentHandIndices);
        }

        UpdatePlayerHand();

        if (statusText) {
          statusText->SetLabel("Your hand received.");
        }
      }
    } else {
      std::cout << "Unhandled message type: "
                << static_cast<int>(message->getMessageType()) << std::endl;
    }

    // TODO: Handle other message types:
    // - PRIV_CARDS_DEALT: Update player's hand display
    /*else if (message->getMessageType() == MessageType::PRIV_CARDS_DEALT) {
            UpdatePlayerHand();
        }*///1118
    // - BRDC_PLAYER_FINISHED: Show finish notification
    // - BRDC_RESULTS: Transition to results screen

  } catch (const std::exception &e) {
    std::cerr << "Error processing server message: " << e.what() << std::endl;
    statusText->SetLabel("Error: " + std::string(e.what()));
  }
}

void MainGameFrame::UpdateGamestate() {
  // Hide placeholder text when game starts
  if (placeholderText) {
    placeholderText->Hide();
  }

  // For demonstration - place player 0's first marble at position 20
  if (playerMarbles.size() > 0) {
    playerMarbles[0][0] = 20;
  }

  // Update status text
  statusText->SetLabel("Game in progress - Brändi Dog Board");

  // Update player info text
  std::string playerInfo = "Player information: ";
  for (size_t i = 0; i < numPlayers; i++) {
    playerInfo += getPlayerDisplayName(i);
    if (i == static_cast<size_t>(client->getPlayerIndex())) {
      playerInfo += " (You)";
    }
    if (i < numPlayers - 1) playerInfo += " | ";
  }
  playerInfoText->SetLabel(playerInfo);

  // Update player name labels
  for (size_t i = 0; i < numPlayers && i < 4; i++) {
    std::string name = getPlayerDisplayName(i);
    wxString playerName = wxString::FromUTF8(name.c_str());

    if (i == static_cast<size_t>(client->getPlayerIndex())) {
      playerName += " (You)";
    }

    if (playerNameLabels[i]) {
      playerNameLabels[i]->SetLabel(playerName);
      // You could highlight current player's turn here
    }
  }

  panel->Refresh();
}

void MainGameFrame::UpdatePositions() {
  // Update status text position
  statusText->SetPosition(wxPoint(10, 10));

  // Hide placeholder text if exists
  if (placeholderText) {
    placeholderText->Hide();
  }

  // Update player info position at bottom of screen
  wxSize size = this->GetClientSize();
  int newY = size.GetHeight() - 30;
  playerInfoText->SetPosition(wxPoint(10, newY));
}

void MainGameFrame::OnResize(wxSizeEvent &event) {
  InitializeBoardData();
  UpdatePositions();
  CalculateUserIconPositions();
  UpdatePlayerHand();
  panel->Refresh();
  this->Update();
  event.Skip();
}

bool MainGameFrame::isPlayerTurn() const {
  // TODO: Implement logic to check if it's player's turn
  return true;
}

void MainGameFrame::warnPlayerTurnOrder() {
  // TODO: Show warning if player tries to act when it's not their turn
  wxMessageBox("It's not your turn!", "Error", wxOK | wxICON_WARNING);
}

void MainGameFrame::OnCardSelected(int cardIndex) {
  // TODO: Implement card selection logic
  if (!isPlayerTurn()) {
    warnPlayerTurnOrder();
    return;
  }

  std::cout << "Card selected: " << cardIndex << std::endl;
  // TODO: Handle card selection based on game rules
}
void MainGameFrame::OnHandCardClicked(size_t cardIndex) {
  if (!moveController) return;
  moveController->onCardClicked(static_cast<int>(cardIndex));
}

//     std::vector<int> handCards = client->getPlayerHand();
//     if (cardIndex < handCards.size()) {
//         int cardValue = handCards[cardIndex];
//         std::cout << "Playing card: " << cardValue << std::endl;

//         // send play to server
//         client->sendPlay(cardValue);
//     }
// }//1118
