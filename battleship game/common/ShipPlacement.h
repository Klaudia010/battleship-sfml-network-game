#pragma once

#include "Coordinate.h"

struct ShipPlacement {
    Coordinate start{};
    int length = 0;
    bool horizontal = true;
};