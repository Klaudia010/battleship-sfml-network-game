#include "GameBoard.h"

GameBoard::GameBoard() {
    clear();
}

void GameBoard::clear() {
    for (auto& row : grid_) {
        row.fill(0);
    }

    for (auto& row : shots_) {
        row.fill(false);
    }

    ships_.clear();
}

bool GameBoard::isInside(const Coordinate& pos) const {
    return pos.row >= 0 && pos.row < Size && pos.col >= 0 && pos.col < Size;
}

bool GameBoard::hasShipAt(const Coordinate& pos) const {
    if (!isInside(pos)) {
        return false;
    }
    return grid_[pos.row][pos.col] == 1;
}

// Checks if the cell has already been shot at
bool GameBoard::hasAlreadyBeenShot(const Coordinate& pos) const {
    if (!isInside(pos)) {
        return false;
    }

    return shots_[pos.row][pos.col];
}

// Finds which ship stands at the given coordinate, returns -1 if no ship is there
int GameBoard::findShipIndexAt(const Coordinate& pos) const {
    for (std::size_t shipIndex = 0; shipIndex < ships_.size(); ++shipIndex) {
        const auto& ship = ships_[shipIndex].placement;

        for (int i = 0; i < ship.length; ++i) {
            Coordinate current{
                ship.start.row + (ship.horizontal ? 0 : i),
                ship.start.col + (ship.horizontal ? i : 0)
            };

            if (current == pos) {
                return static_cast<int>(shipIndex);
            }
        }
    }

    return -1;
}

// Checks if the ship placement touches another ship (including diagonals)
bool GameBoard::touchesAnotherShip(const ShipPlacement& ship) const {
    for (int i = 0; i < ship.length; ++i) {
        int r = ship.start.row + (ship.horizontal ? 0 : i);
        int c = ship.start.col + (ship.horizontal ? i : 0);

        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                Coordinate neighbour{r + dr, c + dc};
                if (isInside(neighbour) && grid_[neighbour.row][neighbour.col] == 1) {
                    return true;
                }
            }
        }
    }

    return false;
}

// Checks if the ship placement overlaps with another ship
bool GameBoard::canPlaceShip(const ShipPlacement& ship) const {
    if (ship.length <= 0) {
        return false;
    }

    for (int i = 0; i < ship.length; ++i) {
        Coordinate pos{
            ship.start.row + (ship.horizontal ? 0 : i),
            ship.start.col + (ship.horizontal ? i : 0)
        };

        if (!isInside(pos)) {
            return false;
        }

        if (grid_[pos.row][pos.col] != 0) {
            return false;
        }
    }

    if (touchesAnotherShip(ship)) {
        return false;
    }

    return true;
}

// Places a ship on the board if the placement is valid, returns true if successful
bool GameBoard::placeShip(const ShipPlacement& ship) {
    if (!canPlaceShip(ship)) {
        return false;
    }

    for (int i = 0; i < ship.length; ++i) {
        Coordinate pos{
            ship.start.row + (ship.horizontal ? 0 : i),
            ship.start.col + (ship.horizontal ? i : 0)
        };

        grid_[pos.row][pos.col] = 1;
    }

    ShipState state;
    state.placement = ship;
    state.hits.resize(ship.length, false);
    ships_.push_back(state);

    return true;
}

// Places all ships from the fleet layout, returns true if successful, false if any ship placement is invalid
bool GameBoard::placeFleet(const FleetLayout& fleet) {
    clear();

    for (const auto& ship : fleet.ships) {
        if (!placeShip(ship)) {
            clear();
            return false;
        }
    }

    return true;
}

// Returns result of the shot (miss, hit, sunk, already shot, invalid)
ShotResult GameBoard::applyShot(const Coordinate& pos) {
    if (!isInside(pos)) {
        return ShotResult::Invalid;
    }

    if (shots_[pos.row][pos.col]) {
        return ShotResult::AlreadyShot;
    }

    shots_[pos.row][pos.col] = true;

    if (!hasShipAt(pos)) {
        return ShotResult::Miss;
    }

    int shipIndex = findShipIndexAt(pos);
    if (shipIndex == -1) {
        return ShotResult::Invalid;
    }

    auto& shipState = ships_[shipIndex];
    const auto& placement = shipState.placement;

    for (int i = 0; i < placement.length; ++i) {
        Coordinate current{
            placement.start.row + (placement.horizontal ? 0 : i),
            placement.start.col + (placement.horizontal ? i : 0)
        };

        if (current == pos) {
            shipState.hits[i] = true;
            break;
        }
    }

    bool sunk = true;
    for (bool hit : shipState.hits) {
        if (!hit) {
            sunk = false;
            break;
        }
    }

    if (sunk) {
        return ShotResult::Sunk;
    }

    return ShotResult::Hit;
}

// Win condition: all ships sunk
bool GameBoard::areAllShipsSunk() const {
    for (const auto& ship : ships_) {
        for (bool hit : ship.hits) {
            if (!hit) {
                return false;
            }
        }
    }

    return true;
}

// Get all cells occupied by the ship at the given coordinate
std::vector<Coordinate> GameBoard::getShipCells(const Coordinate& pos) const {
    std::vector<Coordinate> cells;

    int shipIndex = findShipIndexAt(pos);
    if (shipIndex == -1) {
        return cells;
    }

    const auto& placement = ships_[shipIndex].placement;

    for (int i = 0; i < placement.length; ++i) {
        Coordinate current{
            placement.start.row + (placement.horizontal ? 0 : i),
            placement.start.col + (placement.horizontal ? i : 0)
        };
        cells.push_back(current);
    }

    return cells;
}

// Exports the current fleet layout for saving/loading or network synchronization purposes
FleetLayout GameBoard::exportFleetLayout() const {
    FleetLayout layout;

    for (int r = 0; r < Size; ++r) {
        for (int c = 0; c < Size; ++c) {
            layout.grid[r][c] = grid_[r][c];
        }
    }

    for (const auto& ship : ships_) {
        layout.ships.push_back(ship.placement);
    }

    return layout;
}

// Exports the full state of the game board for saving/loading or network synchronization purposes
GameBoardSnapshot GameBoard::exportSnapshot() const {
    GameBoardSnapshot snapshot;
    snapshot.fleet = exportFleetLayout();
    snapshot.shots = shots_;
    return snapshot;
}

// Imports the full state of the game board from a snapshot, returns true if successful, false if the snapshot is invalid
bool GameBoard::importSnapshot(const GameBoardSnapshot& snapshot) {
    clear();

    if (!placeFleet(snapshot.fleet)) {
        return false;
    }

    for (int row = 0; row < Size; ++row) {
        for (int col = 0; col < Size; ++col) {
            if (snapshot.shots[row][col]) {
                Coordinate pos{ row, col };
                ShotResult result = applyShot(pos);

                if (result == ShotResult::Invalid || result == ShotResult::AlreadyShot) {
                    return false;
                }
            }
        }
    }

    return true;
}
