#pragma once

#include "LocalGameSave.h"
#include "../Board.h"
#include "../core/GameBoard.h"

// Helper functions to convert between the full LocalGameSave structure and a flattened version suitable for serialization.
inline FlatFleetLayout flattenLayout(const FleetLayout& original) {
    FlatFleetLayout flat;
    flat.shipCount = std::min(static_cast<int>(original.ships.size()), 10);
    for (int r = 0; r < 10; ++r)
        for (int c = 0; c < 10; ++c)
            flat.grid[r][c] = original.grid[r][c];

    for (int i = 0; i < flat.shipCount; ++i)
        flat.ships[i] = original.ships[i];
    return flat;
}

// Convert a flattened fleet layout back to the original structure - vector of ships and grid.
inline FleetLayout unflattenLayout(const FlatFleetLayout& flat) {
    FleetLayout original;
    for (int r = 0; r < 10; ++r)
        for (int c = 0; c < 10; ++c)
            original.grid[r][c] = flat.grid[r][c];

    for (int i = 0; i < flat.shipCount; ++i)
        original.ships.push_back(flat.ships[i]);
    return original;
}

// Convert the full LocalGameSave structure to a flattened version for serialization.
inline FlatLocalGameSave convertToFlat(const LocalGameSave& s) {
    FlatLocalGameSave f;
    f.hasSavedGame = s.hasSavedGame;
    f.phase = s.phase;
    f.currentTurn = s.currentTurn;
    f.player1Ready = s.player1Ready;
    f.player2Ready = s.player2Ready;
    f.player1Layout = flattenLayout(s.player1Layout);
    f.player2Layout = flattenLayout(s.player2Layout);
    

    f.playerLogic.fleet = flattenLayout(s.playerLogic.fleet);
    f.enemyLogic.fleet = flattenLayout(s.enemyLogic.fleet);
    for(int r=0; r<10; ++r) for(int c=0; c<10; ++c) {
        f.playerLogic.shots[r][c] = s.playerLogic.shots[r][c];
        f.enemyLogic.shots[r][c] = s.enemyLogic.shots[r][c];
    }

    f.playerBoardView.fleet = flattenLayout(s.playerBoardView.fleet);
    f.playerBoardView.shipsVisible = s.playerBoardView.shipsVisible;
    f.enemyBoardView.fleet = flattenLayout(s.enemyBoardView.fleet);
    f.enemyBoardView.shipsVisible = s.enemyBoardView.shipsVisible;
    for(int r=0; r<10; ++r) for(int c=0; c<10; ++c) {
        f.playerBoardView.marks[r][c] = s.playerBoardView.marks[r][c];
        f.enemyBoardView.marks[r][c] = s.enemyBoardView.marks[r][c];
    }
    return f;
}

// Convert a flattened game save back to the full LocalGameSave structure.
inline LocalGameSave buildLocalGameSave(
    GamePhase phase,
    BattleTurn currentTurn,
    bool player1Ready,
    bool player2Ready,
    const FleetLayout& player1Layout,
    const FleetLayout& player2Layout,
    const GameBoard& playerLogicBoard,
    const GameBoard& enemyLogicBoard,
    const Board& playerBoard,
    const Board& enemyBoard
) {
    LocalGameSave save;
    save.hasSavedGame = true;

    save.phase = phase;
    save.currentTurn = currentTurn;
    save.player1Ready = player1Ready;
    save.player2Ready = player2Ready;

    save.player1Layout = player1Layout;
    save.player2Layout = player2Layout;

    save.playerLogic = playerLogicBoard.exportSnapshot();
    save.enemyLogic = enemyLogicBoard.exportSnapshot();

    save.playerBoardView = playerBoard.exportViewSnapshot();
    save.enemyBoardView = enemyBoard.exportViewSnapshot();

    return save;
}