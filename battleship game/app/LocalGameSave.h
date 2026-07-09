#pragma once

#include "../common/GamePhase.h"
#include "../common/BattleTurn.h"
#include "../common/GameBoardSnapshot.h"
#include "../common/BoardViewSnapshot.h"
#include "../common/FleetLayout.h"

struct FlatFleetLayout {
    int grid[10][10];
    ShipPlacement ships[10];
    int shipCount = 0;
};

struct FlatGameBoardSnapshot {
    FlatFleetLayout fleet;
    bool shots[10][10];
};

struct FlatBoardViewSnapshot {
    FlatFleetLayout fleet;
    BoardMarkSnapshot marks[10][10];
    bool shipsVisible = false;
};

// This struct is used for saving and loading the local game state to a file.
struct FlatLocalGameSave {
    bool hasSavedGame = false;
    GamePhase phase;
    BattleTurn currentTurn;
    bool player1Ready;
    bool player2Ready;
    FlatFleetLayout player1Layout;
    FlatFleetLayout player2Layout;
    FlatGameBoardSnapshot playerLogic;
    FlatGameBoardSnapshot enemyLogic;
    FlatBoardViewSnapshot playerBoardView;
    FlatBoardViewSnapshot enemyBoardView;
};

// This struct represents the in-memory game state used during local play, which can be saved to or loaded from a file.
struct LocalGameSave {
    bool hasSavedGame = false;

    GamePhase phase = GamePhase::Player1Setup;
    BattleTurn currentTurn = BattleTurn::Player1;

    bool player1Ready = false;
    bool player2Ready = false;

    FleetLayout player1Layout;
    FleetLayout player2Layout;

    GameBoardSnapshot playerLogic;
    GameBoardSnapshot enemyLogic;

    BoardViewSnapshot playerBoardView;
    BoardViewSnapshot enemyBoardView;

    void clear() {
        hasSavedGame = false;
        phase = GamePhase::Player1Setup;
        currentTurn = BattleTurn::Player1;
        player1Ready = false;
        player2Ready = false;

        player1Layout.clear();
        player2Layout.clear();

        playerLogic.clear();
        enemyLogic.clear();

        playerBoardView.clear();
        enemyBoardView.clear();
    }
};