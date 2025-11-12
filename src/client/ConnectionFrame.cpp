#include "ConnectionFrame.hpp"

wxIMPLEMENT_APP(BraendiDogGame);

bool BraendiDogGame::OnInit() {
  wxInitAllImageHandlers();

    // Create the connection frame
    auto connectionFrame = new ConnectionFrame(nullptr);
    connectionFrame->Show(true);
    return true;
}
// Connection Frame
ConnectionFrame::ConnectionFrame(wxWindow *parent) :
    wxFrame(nullptr, wxID_ANY, "Connect to Server", wxDefaultPosition, wxSize(500, 400)) {
    auto verticalLayout = new wxBoxSizer(wxVERTICAL);

  auto logo =
      new ImagePanel(this, "../assets/braendi_dog_logo.png", wxBITMAP_TYPE_ANY,
                     wxDefaultPosition, wxSize(200, 250));
  verticalLayout->Add(logo, 0, wxALIGN_CENTER | wxTOP | wxLEFT | wxRIGHT, 10);

    this->serverAddressField = new InputField(this, "Server Address:", 100, "127.0.0.1", 240);
    verticalLayout->Add(this->serverAddressField, 0, wxTOP | wxLEFT | wxRIGHT, 10);

    this->portField = new InputField(this, "Port:", 100, "12345", 240);
    verticalLayout->Add(this->portField, 0, wxTOP | wxLEFT | wxRIGHT, 10);

    this->playerNameField = new InputField(this, "Player Name:", 100, randNameGenerator(), 240);
    verticalLayout->Add(this->playerNameField, 0, wxTOP | wxLEFT | wxRIGHT, 10);

    auto connectButton = new wxButton(this, wxID_ANY, "Connect", wxDefaultPosition, wxDefaultSize);
    connectButton->Bind(wxEVT_BUTTON, &ConnectionFrame::OnConnectButtonClicked, this);
    verticalLayout->Add(connectButton, 0, wxALIGN_CENTER | wxALL, 10);

    this->SetSizerAndFit(verticalLayout);
}

void ConnectionFrame::OnConnectButtonClicked(wxCommandEvent &event) {
    std::cout << "Connect Button Clicked\n" << std::flush;
    std::string serverAddress = serverAddressField->getValue().ToStdString();
    std::cout << "Server Address " << serverAddress << "\n" << std::flush;
    int port = std::stoi(portField->getValue().ToStdString());
    std::cout << "Port " << port << "\n" << std::flush;
    std::string playerName = playerNameField->getValue().ToStdString();
    std::cout << "Player Name " << playerName << "\n" << std::flush;

    try {
        auto client = new Client(serverAddress, port, playerName);
        // Transition to the LobbyFrame
        auto lobbyFrame = new LobbyFrame(this, client);

        // get current frame's position
        wxPoint currentPos = this->GetPosition();

        // Set the position of the new frame to be the same as the connection Frame
        lobbyFrame->SetPosition(currentPos);
        lobbyFrame->Show(true);

        this->Close(); // Close the ConnectionFrame
        std::cout << "Closing Connection Frame" << std::endl;
    } catch (const std::runtime_error &e) {
        wxMessageBox("Failed to connect to server: " + std::string(e.what()), "Error", wxOK | wxICON_ERROR);
    }
}

wxString ConnectionFrame::randNameGenerator() const {
    // Generate a random name for the player
    const std::vector<std::string> names_1 = {"The Brave",   "The Wise",        "The Swift",      "The Bold",
                                              "The Cunning", "The Fearless",    "The Just",       "The Kind",
                                              "The Strong",  "The Clever",      "The Quick",      "The Loyal",
                                              "The Daring",  "The Witty",       "The Charming",   "The Fierce",
                                              "The Gentle",  "The Adventurous", "The Mysterious", "The Radiant"};

    const std::vector<std::string> names_2 = {"Lama",  "Kangaroo", "Penguin", "Elephant", "Tiger", "Lion",  "Giraffe",
                                              "Zebra", "Panda",    "Koala",   "Dolphin",  "Whale", "Eagle", "Falcon",
                                              "Hawk",  "Owl",      "Fox",     "Wolf",     "Bear"};
    // Seed the random number generator
    srand(static_cast<unsigned int>(time(nullptr)));
    return wxString(names_1[rand() % names_1.size()] + " " + names_2[rand() % names_2.size()]);
}
