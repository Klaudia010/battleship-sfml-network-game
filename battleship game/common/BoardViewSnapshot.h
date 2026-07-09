#pragma once

#include <array>
#include "FleetLayout.h"

enum class BoardMarkSnapshot {
    None,
    Miss,
    Hit,
    Sunk
};

// captures the visible state of a board for saving/loading or network synchronization purposes
struct BoardViewSnapshot {
    FleetLayout fleet;
    std::array<std::array<BoardMarkSnapshot, 10>, 10> marks{};
    bool shipsVisible = false;

    void clear() {
        fleet.clear();
        shipsVisible = false;

        for (auto& row : marks) {
            row.fill(BoardMarkSnapshot::None);
        }
    }
};