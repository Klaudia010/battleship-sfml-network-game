#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <string>

#include "../common/GameMode.h"
#include "../common/GamePhase.h"
#include "../common/BattleTurn.h"
#include "../common/FleetLayout.h"
#include "../common/ShotResult.h"
#include "../core/GameBoard.h"
#include "../Board.h"
#include "../Button.h"
#include "StatusPanel.h"

using LocalStatusUpdater = std::function<void(
    const std::string&,
    const std::string&,
    const std::string&
)>;

void handleLocalEvent(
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
    Button& btnRandomLeft,
    Button& btnReadyLeft,
    Button& btnRandomRight,
    Button& btnReadyRight,
    Button& btnStart,
    Button& btnPlayAgain,
    Button& btnBackMenu,
    sf::RenderWindow& window,
    const sf::Event& event,
    const LocalStatusUpdater& updateStatus
);

// Update the local game state based on the current phase and turn, applying logic for shots, ship placements, and turn transitions.
void updateLocalGame(
    GamePhase phase,
    BattleTurn currentTurn,
    Board& playerBoard,
    Board& enemyBoard,
    sf::RenderWindow& window
);

// Draw the local game view based on the current phase and turn, including boards, buttons, and status panels.
void drawLocalGame(
    GamePhase phase,
    BattleTurn currentTurn,
    Board& playerBoard,
    Board& enemyBoard,
    Button& btnRandomLeft,
    Button& btnReadyLeft,
    Button& btnRandomRight,
    Button& btnReadyRight,
    Button& btnStart,
    Button& btnPlayAgain,
    Button& btnBackMenu,
    StatusPanel& statusPanelLeft,
    StatusPanel& statusPanelRight,
    sf::RenderWindow& window
);