#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <string>

#include "../common/GamePhase.h"
#include "../common/BattleTurn.h"
#include "../common/FleetLayout.h"
#include "../core/GameBoard.h"
#include "../network/NetworkSetup.h"
#include "../Board.h"
#include "../Button.h"
#include "StatusPanel.h"

// Function declarations for handling network game flow, including event handling, game state updates, and rendering.
using NetworkStatusUpdater = std::function<void(
    const std::string&,
    const std::string&,
    const std::string&
)>;

using NetworkBoolCallback = std::function<bool()>;
using NetworkVoidCallback = std::function<void()>;

// Handle SFML events specific to the network game mode, such as button clicks and network messages.
void handleNetworkGameEvent(
    GameMode& gameMode,
    GamePhase& phase,
    BattleTurn& currentTurn,
    bool& player1Ready,
    bool& networkStartRequested,
    bool& networkPlayAgainRequested,
    GameBoard& playerLogicBoard,
    Board& playerBoard,
    Board& enemyBoard,
    Button& btnRandomLeft,
    Button& btnReadyLeft,
    Button& btnStart,
    Button& btnPlayAgain,
    Button& btnBackMenu,
    NetworkSetup& networkSetup,
    sf::RenderWindow& window,
    const sf::Event& event,
    const NetworkStatusUpdater& updateStatus,
    const NetworkBoolCallback& isMyTurn,
    const NetworkVoidCallback& updateNetworkTitle,
    FleetLayout& player1Layout, 
    FleetLayout& player2Layout,
    bool& player2Ready,
    GameBoard& enemyLogicBoard
);

// Update the game state based on network messages, player actions, and game logic during the network game mode.
void updateNetworkGame(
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
    NetworkSetup& networkSetup,
    sf::RenderWindow& window,
    const NetworkStatusUpdater& updateStatus,
    const NetworkBoolCallback& isMyTurn,
    const NetworkVoidCallback& resetNetworkView,
    const NetworkVoidCallback& updateNetworkTitle
);

// Render the appropriate UI elements and game boards based on the current phase of the network game mode.
void drawNetworkGame(
    GamePhase phase,
    bool player1Ready,
    Board& playerBoard,
    Board& enemyBoard,
    Button& btnRandomLeft,
    Button& btnReadyLeft,
    Button& btnStart,
    Button& btnPlayAgain,
    Button& btnBackMenu,
    StatusPanel& statusPanelLeft,
    StatusPanel& statusPanelRight,
    NetworkSetup& networkSetup,
    sf::RenderWindow& window
);