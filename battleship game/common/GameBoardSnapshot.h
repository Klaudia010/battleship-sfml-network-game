#pragma once

#include <array>
#include "FleetLayout.h"

// captures the full state of a player's game board for saving/loading or network synchronization purposes
struct GameBoardSnapshot {
    FleetLayout fleet;
    std::array<std::array<bool, 10>, 10> shots{};

    void clear() {
        fleet.clear();
        for (auto& row : shots) {
            row.fill(false);
        }
    }
};