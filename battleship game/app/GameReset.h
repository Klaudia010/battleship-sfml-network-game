#pragma once

#include "../Board.h"
#include "../core/GameBoard.h"
#include "../common/GamePhase.h"
#include "../common/BattleTurn.h"
#include "../common/FleetLayout.h"

/// Reset the full game state, UI boards, and player layouts to the initial setup.
inline void resetGameState(
    GamePhase& phase,
    BattleTurn& currentTurn,
    FleetLayout& player1Layout,
    FleetLayout& player2Layout,
    bool& player1Ready,
    bool& player2Ready,
    GameBoard& playerLogicBoard,
    GameBoard& enemyLogicBoard,
    Board& playerBoard,
    Board& enemyBoard
) {
    phase = GamePhase::Player1Setup;
    currentTurn = BattleTurn::Player1;

    player1Layout.clear();
    player2Layout.clear();

    player1Ready = false;
    player2Ready = false;

    playerLogicBoard.clear();
    enemyLogicBoard.clear();

    playerBoard.clearBattleMarks();
    enemyBoard.clearBattleMarks();

    playerBoard.clearHover();
    enemyBoard.clearHover();

    playerBoard.clearSelectedCell();
    enemyBoard.clearSelectedCell();

    playerBoard.setShipsVisible(true);
    enemyBoard.setShipsVisible(false);

    FleetLayout emptyLayout;
    enemyBoard.importFleetLayout(emptyLayout);

    playerBoard.placeShipsRandomly();
}