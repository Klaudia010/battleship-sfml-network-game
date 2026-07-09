#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <string>

#include "../windows/Menu.h"
#include "../windows/Tutorial.h"
#include "../network/NetworkSetup.h"
#include "../common/GameMode.h"
#include "../common/GamePhase.h"
#include "../common/BattleTurn.h"
#include "../common/FleetLayout.h"
#include "../core/GameBoard.h"
#include "../Board.h"

// Function declarations for handling menu and tutorial events, as well as rendering the menu and tutorial screens.
using StatusUpdater = std::function<void(
    const std::string&,
    const std::string&,
    const std::string&
)>;

// Handle SFML events specific to the main menu, such as button clicks and navigation.
void handleMenuEvent(
    Menu& mainMenu,
    GameMode& gameMode,
    GamePhase& phase,
    BattleTurn& currentTurn,
    FleetLayout& player1Layout,
    FleetLayout& player2Layout,
    bool& player1Ready,
    bool& player2Ready,
    GameBoard& playerLogicBoard,
    GameBoard& enemyLogicBoard,
    Board& playerBoard,
    Board& enemyBoard,
    sf::RenderWindow& window,
    const sf::Event& event,
    const StatusUpdater& updateStatus
);

// Handle SFML events specific to the tutorial screen, such as button clicks and navigation.
void handleTutorialEvent(
    Tutorial& tutorial,
    GameMode& gameMode,
    sf::RenderWindow& window,
    const sf::Event& event
);

// Handle SFML events specific to the network setup screen, such as button clicks and network configuration.
void handleNetworkSetupEvent(
    NetworkSetup& networkSetup,
    GameMode& gameMode,
    GamePhase& phase,
    BattleTurn& currentTurn,
    FleetLayout& player1Layout,
    FleetLayout& player2Layout,
    bool& player1Ready,
    bool& player2Ready,
    bool& networkStartRequested,
    bool& networkPlayAgainRequested,
    GameBoard& playerLogicBoard,
    GameBoard& enemyLogicBoard,
    Board& playerBoard,
    Board& enemyBoard,
    sf::RenderWindow& window,
    const sf::Event& event,
    const StatusUpdater& updateStatus,
    const std::function<void()>& resetNetworkView,
    const std::function<void()>& updateNetworkTitle
);

void drawMenuScreen(Menu& mainMenu, sf::RenderWindow& window);
void drawTutorialScreen(Tutorial& tutorial, sf::RenderWindow& window);
void drawNetworkSetupScreen(NetworkSetup& networkSetup, sf::RenderWindow& window);