#pragma once

#include <array>
#include <vector>
#include "ShipPlacement.h"

// Represents the layout of a player's fleet, including ship placements and a grid for quick lookup during game logic processing.
struct FleetLayout {
    static constexpr int BoardSize = 10;

    std::vector<ShipPlacement> ships;
    std::array<std::array<int, BoardSize>, BoardSize> grid{};

    void clear() {
        ships.clear();
        for (auto& row : grid) {
            row.fill(0);
        }
    }
};