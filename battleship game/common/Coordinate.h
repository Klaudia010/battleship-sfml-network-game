#pragma once

// Represents a coordinate on the game board, used for tracking ship placements and shot targets.
struct Coordinate {
    int row = 0;
    int col = 0;

    bool operator==(const Coordinate& other) const {
        return row == other.row && col == other.col;
    }
};