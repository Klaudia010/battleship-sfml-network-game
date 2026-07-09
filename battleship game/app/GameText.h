#pragma once

#include <string>
#include "../common/BattleTurn.h"
#include "../common/GamePhase.h"
#include "../common/ShotResult.h"

// Utility functions to convert game state enums and coordinates into user-friendly text for display in the UI.
std::string battleTurnToText(BattleTurn turn);
std::string phaseToText(GamePhase phase);
std::string shotResultToText(ShotResult result);
std::string coordinateToText(int row, int col);