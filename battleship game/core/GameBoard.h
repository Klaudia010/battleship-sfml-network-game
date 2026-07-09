#pragma once

#include <array>
#include <vector>
#include "../common/Coordinate.h"
#include "../common/FleetLayout.h"
#include "../common/ShipPlacement.h"
#include "../common/ShotResult.h"
#include "../common/GameBoardSnapshot.h"

/* GameBoard class to manage the internal game state, including ship placements, shot processing, 
and providing snapshots for saving/loading game state.*/
class GameBoard {
public:
    static constexpr int Size = 10;

    GameBoard();

    void clear();

    // Ship placement methods
    bool canPlaceShip(const ShipPlacement& ship) const;
    bool placeShip(const ShipPlacement& ship);
    bool placeFleet(const FleetLayout& fleet);

    // Battle methods
    bool hasShipAt(const Coordinate& pos) const;
    bool hasAlreadyBeenShot(const Coordinate& pos) const;
    ShotResult applyShot(const Coordinate& pos);
    bool areAllShipsSunk() const;
    std::vector<Coordinate> getShipCells(const Coordinate& pos) const;

    // Snapshot methods for saving/loading game state
    FleetLayout exportFleetLayout() const;
    GameBoardSnapshot exportSnapshot() const;
    bool importSnapshot(const GameBoardSnapshot& snapshot);

private:
    struct ShipState {
        ShipPlacement placement;
        std::vector<bool> hits;
    };

    // Internal representation of the board state
    std::array<std::array<int, Size>, Size> grid_{};
    std::array<std::array<bool, Size>, Size> shots_{};
    std::vector<ShipState> ships_;

    // Helper methods for placement validation and shot processing
    bool isInside(const Coordinate& pos) const;
    bool touchesAnotherShip(const ShipPlacement& ship) const;
    int findShipIndexAt(const Coordinate& pos) const;
};
