#include "MainGamePanel.hpp"

#include <wx/event.h>

#include <iostream>
#include <set>
#include <wx/event.h>

#include "client/client.hpp"
#include "shared/messages.hpp"

// MainGameFrame 
MainGameFrame::MainGameFrame(const wxString& title, Client* client,
                             const unsigned int numPlayers)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1000, 700)),
      client(client),
      numPlayers(numPlayers) {
  // Create main panel with white background
  panel = new wxPanel(this, wxID_ANY);
  panel->SetBackgroundColour(*wxWHITE);
  
  InitializeBoardData();
  
  // 
  playerMarbles.resize(numPlayers);
  for (unsigned int i = 0; i < numPlayers; i++) {
    playerMarbles[i].resize(4, -1); 
  }

  // Status text at the top
  statusText = new wxStaticText(panel, wxID_ANY, "Waiting for game to start...",
                                wxPoint(10, 10));
  statusText->SetFont(wxFont(12, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL,
                             wxFONTWEIGHT_NORMAL));

    InitializeBoardData();

    //
    playerMarbles.resize(numPlayers);
    for (unsigned int i = 0; i < numPlayers; i++) {
        playerMarbles[i].resize(4, -1);
    }

    // Status text at the top
    statusText = new wxStaticText(panel, wxID_ANY, "Waiting for game to start...", wxPoint(10, 10));
    statusText->SetFont(wxFont(12, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));

    // Player info text at bottom
    playerInfoText = new wxStaticText(panel, wxID_ANY, "Player Info", wxPoint(10, 40));

    // Create placeholder text (will be hidden when game board is drawn)
    placeholderText = new wxStaticText(panel, wxID_ANY, "Brändi Dog - Game Screen", wxPoint(300, 250));
    placeholderText->SetFont(wxFont(18, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));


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

    std::cout << "MainGameFrame initialized with " << numPlayers << " players" << std::endl;


    UpdateGamestate();
}

void MainGameFrame::InitializeBoardData() {

    std::vector<wxPoint> points = {
            // anti-clockwise

            wxPoint(179, 749), wxPoint(212, 716), wxPoint(245, 683), wxPoint(278, 650), // 0,1,2,3
            wxPoint(311, 617), wxPoint(355, 631), wxPoint(403, 635), wxPoint(447, 631), // 4,5,6,7
            wxPoint(490, 618), wxPoint(523, 651), wxPoint(556, 684), wxPoint(589, 717), // 8,9,10,11
            wxPoint(622, 750), wxPoint(659, 724), wxPoint(693, 694), wxPoint(724, 660), // 12,13,14,15
            wxPoint(750, 623), wxPoint(717, 590), wxPoint(684, 557), wxPoint(651, 524), // 16,17,18,19
            wxPoint(618, 491), wxPoint(632, 446), wxPoint(636, 400), wxPoint(632, 355), // 20,21,22,23
            wxPoint(618, 311), wxPoint(651, 278), wxPoint(684, 245), wxPoint(717, 212), // 24,25,26,27
            wxPoint(750, 179), wxPoint(724, 143), wxPoint(694, 109), wxPoint(660, 79), // 28,29,30,31
            wxPoint(624, 52),  wxPoint(591, 85),  wxPoint(558, 118), wxPoint(525, 151), // 32,33,34,35
            wxPoint(492, 184), wxPoint(444, 170), wxPoint(401, 166), wxPoint(355, 171), // 36,37,38,39
            wxPoint(312, 184), wxPoint(279, 151), wxPoint(246, 118), wxPoint(213, 85), // 40,41,42,43
            wxPoint(180, 52),  wxPoint(143, 78),  wxPoint(109, 110), wxPoint(78, 144), // 44,45,46,47
            wxPoint(52, 181),  wxPoint(85, 214),  wxPoint(118, 247), wxPoint(151, 280), // 48,49,50,51
            wxPoint(184, 313), wxPoint(171, 357), wxPoint(167, 404), wxPoint(172, 449), // 52,53,54,55
            wxPoint(185, 491), wxPoint(152, 524), wxPoint(119, 557), wxPoint(86, 590), // 56,57,58,59
            wxPoint(53, 623),  wxPoint(79, 660),  wxPoint(109, 693), wxPoint(143, 724), // 60,61,62,63
            wxPoint(261, 749), wxPoint(306, 749), wxPoint(351, 749), wxPoint(396, 749), // blue home: 64, 65, 66, 67
            wxPoint(173, 675), wxPoint(169, 629), wxPoint(202, 596), wxPoint(235, 563), // blue finish: 68, 69, 70, 71
            wxPoint(750, 541), wxPoint(750, 496), wxPoint(750, 451), wxPoint(750, 406), // green home: 72, 73, 74, 75
            wxPoint(677, 629), wxPoint(630, 633), wxPoint(597, 600), wxPoint(564, 567), // green finish: 76, 77, 78, 79
            wxPoint(542, 52),  wxPoint(497, 52),  wxPoint(452, 52),  wxPoint(407, 52), // red home: 80, 81, 82, 83
            wxPoint(629, 122), wxPoint(633, 169), wxPoint(600, 202), wxPoint(567, 235), // red finish: 84, 85, 86, 87
            wxPoint(52, 263),  wxPoint(52, 308),  wxPoint(52, 353),  wxPoint(52, 398), // yellow home: 88, 89, 90, 91
            wxPoint(124, 175), wxPoint(171, 171), wxPoint(204, 204), wxPoint(237, 237), // yellow finish: 92, 93, 94, 95
    };


    wxSize panelSize = panel->GetSize();
    int minX = 1000, minY = 1000, maxX = 0, maxY = 0;
    for (const wxPoint &p: points) {
        minX = std::min(minX, p.x);
        minY = std::min(minY, p.y);
        maxX = std::max(maxX, p.x);
        maxY = std::max(maxY, p.y);
    }

    int boardWidth = maxX - minX;
    int boardHeight = maxY - minY;
    double scaleFactor = 1.0;
    if (boardWidth > panelSize.GetWidth() * 0.8 || boardHeight > panelSize.GetHeight() * 0.8) {
        double scaleX = (panelSize.GetWidth() * 0.8) / boardWidth;
        double scaleY = (panelSize.GetHeight() * 0.8) / boardHeight;
        scaleFactor = std::min(scaleX, scaleY);
    }


    for (wxPoint &p: points) {
        p.x = static_cast<int>((p.x - minX) * scaleFactor);
        p.y = static_cast<int>((p.y - minY) * scaleFactor);
    }


    int offsetX = (panelSize.GetWidth() - boardWidth * scaleFactor) / 2;
    int offsetY = (panelSize.GetHeight() - boardHeight * scaleFactor) / 2;


    for (wxPoint &p: points) {
        p.x += offsetX;
        p.y += offsetY;
    }

    boardSpots = points;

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
    spotGroups["track"] = {1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 17, 18, 19, 20, 21,
                           22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42,
                           43, 44, 45, 46, 47, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63};
}

void MainGameFrame::OnPaint(wxPaintEvent &event) {
    wxPaintDC dc(panel);
    DrawBoard(dc);
    DrawMarbles(dc);
}

void MainGameFrame::DrawBoard(wxDC &dc) {
    // paint background
    dc.SetBrush(wxBrush(wxColour(240, 212, 175)));
    dc.SetPen(wxPen(wxColour(240, 212, 175), 0));
    dc.DrawRectangle(0, 0, panel->GetSize().GetWidth(), panel->GetSize().GetHeight());

    // define colors for different areas
    std::map<std::string, wxColour> colorMap = {
            {"yellow_home", wxColour(239, 189, 56)},  {"yellow_finish", wxColour(239, 189, 56)},
            {"yellow_start", wxColour(239, 189, 56)}, {"red_home", wxColour(204, 58, 49)},
            {"red_finish", wxColour(204, 58, 49)},    {"red_start", wxColour(204, 58, 49)},
            {"green_home", wxColour(26, 89, 32)},     {"green_finish", wxColour(26, 89, 32)},
            {"green_start", wxColour(26, 89, 32)},    {"blue_home", wxColour(65, 86, 183)},
            {"blue_finish", wxColour(65, 86, 183)},   {"blue_start", wxColour(65, 86, 183)},
            {"track", wxColour(182, 153, 113)}};

    // draw spots
    for (const auto &group: spotGroups) {
        const std::string &name = group.first;
        const wxColour color = colorMap[name];

        const bool isFinish = name.find("finish") != std::string::npos;
        const bool isStart = name.find("start") != std::string::npos;
        const bool isHome = name.find("home") != std::string::npos;
        const bool isTrack = name == "track";

        for (int idx: group.second) {
            if (idx >= static_cast<int>(boardSpots.size()))
                continue;

            if (isFinish || isStart) {
                // Outline only (white interior), in the group's color
                dc.SetBrush(wxBrush(wxColour(182, 153, 113))); // or wxTRANSPARENT_BRUSH
                dc.SetPen(wxPen(color, 4));
            } else if (isHome) {
                // Filled with the group's color
                dc.SetBrush(wxBrush(color)); // filled with color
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
}

void MainGameFrame::DrawMarbles(wxDC &dc) {
    // define colors for players
    const wxColour playerMarbleColors[4] = {
            wxColour(255, 0, 0), // red
            wxColour(0, 0, 255), // blue
            wxColour(255, 255, 0), // yellow
            wxColour(0, 180, 0) // green
    };


    // for (size_t playerIdx = 0; playerIdx < playerMarbles.size(); playerIdx++) {
    //     dc.SetBrush(wxBrush(playerMarbleColors[playerIdx % 4]));
    //     dc.SetPen(wxPen(wxColour(0, 0, 0), 1));

    //     for (size_t marbleIdx = 0; marbleIdx < playerMarbles[playerIdx].size(); marbleIdx++) {
    //         int position = playerMarbles[playerIdx][marbleIdx];

    //
    //         if (position >= 0 && position < static_cast<int>(boardSpots.size())) {
    //             dc.DrawCircle(boardSpots[position], 10);
    //         }
    //
    //         else {
    //
    //             std::string homeBase;
    //             switch (playerIdx % 4) {
    //                 case 0: homeBase = "red_home"; break;
    //                 case 1: homeBase = "blue_home"; break;
    //                 case 2: homeBase = "yellow_home"; break;
    //                 case 3: homeBase = "green_home"; break;
    //             }

    //
    //             if (spotGroups.find(homeBase) != spotGroups.end() &&
    //                 marbleIdx < spotGroups[homeBase].size()) {
    //                 int homeIdx = spotGroups[homeBase][marbleIdx];
    //                 if (homeIdx < static_cast<int>(boardSpots.size())) {
    //                     dc.DrawCircle(boardSpots[homeIdx], 10);
    //                 }
    //             }
    //         }
    //     }
    // }
}

void MainGameFrame::OnMarbleClicked(wxMouseEvent &event) {

    if (!isPlayerTurn()) {
        warnPlayerTurnOrder();
        return;
    }

    wxPoint clickPos = event.GetPosition();


    for (size_t i = 0; i < boardSpots.size(); i++) {
        wxPoint pos = boardSpots[i];


        double distance = std::sqrt(std::pow(clickPos.x - pos.x, 2) + std::pow(clickPos.y - pos.y, 2));


        if (distance <= 12) {
            std::cout << "Spot clicked: " << i << std::endl;


            break;
        }
    }

    event.Skip();
}

void MainGameFrame::OnServerUpdate(wxThreadEvent &event) {
    try {
        nlohmann::json messageJson = nlohmann::json::parse(event.GetString().ToStdString());

    auto message = Message::fromJson(messageJson);

    std::cout << "Received message type: "
              << static_cast<int>(message->getMessageType()) << std::endl;

    if (message->getMessageType() == MessageType::BRDC_GAMESTATE_UPDATE) {
      std::cout << "Game state update received" << std::endl;

      // TODO: When implementing Brändi Dog:
      // - Deserialize game state
      // - Update board display
      // - Update marble positions
      // - Highlight valid moves if player's turn

      UpdateGamestate();
      
      statusText->SetLabel("Game in progress");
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

    if (placeholderText) {
        placeholderText->Hide();
    }


    if (playerMarbles.size() > 0) {

        playerMarbles[0][0] = 20;
    }


    statusText->SetLabel("Game in progress - Brändi Dog Board");


    std::string playerInfo = "Player information: ";
    for (size_t i = 0; i < numPlayers; i++) {
        playerInfo += "Player " + std::to_string(i + 1);
        if (i == static_cast<size_t>(client->getPlayerIndex())) {
            playerInfo += " (You)";
        }
        if (i < numPlayers - 1)
            playerInfo += " | ";
    }
    playerInfoText->SetLabel(playerInfo);


    panel->Refresh();
}

void MainGameFrame::UpdatePositions() {

    statusText->SetPosition(wxPoint(10, 10));


    if (placeholderText) {
        placeholderText->Hide();
    }


    wxSize size = this->GetClientSize();
    int newY = size.GetHeight() - 30;
    playerInfoText->SetPosition(wxPoint(10, newY));
}

void MainGameFrame::OnResize(wxSizeEvent &event) {
    InitializeBoardData();
    UpdatePositions();
    panel->Refresh();
    this->Update();
    event.Skip();
}

bool MainGameFrame::isPlayerTurn() const {
    // TODO
    return true;
}

void MainGameFrame::warnPlayerTurnOrder() {
    // TODO
    wxMessageBox("It's not your turn!", "Error", wxOK | wxICON_WARNING);
}

void MainGameFrame::OnCardSelected(int cardIndex) {
    // TODO
    if (!isPlayerTurn()) {
        warnPlayerTurnOrder();
        return;
    }

    std::cout << "Card selected: " << cardIndex << std::endl;
    // TODO
}
