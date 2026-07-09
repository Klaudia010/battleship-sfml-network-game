#pragma once

#include "../Board.h"
#include "../common/GameMode.h"
#include "../common/GamePhase.h"

/// Enable setup interaction only on the board that should be active for the current mode and phase.
inline void applySetupInteractionMode(
    GameMode gameMode,
    GamePhase phase,
    Board& playerBoard,
    Board& enemyBoard
) {
    playerBoard.setSetupInteractionEnabled(false);
    enemyBoard.setSetupInteractionEnabled(false);

    if (gameMode == GameMode::Local) {
        if (phase == GamePhase::Player1Setup) {
            playerBoard.setSetupInteractionEnabled(true);
        }
        else if (phase == GamePhase::Player2Setup) {
            enemyBoard.setSetupInteractionEnabled(true);
        }
    }
    else if (gameMode == GameMode::NetworkGame) {
        if (phase == GamePhase::Player1Setup) {
            playerBoard.setSetupInteractionEnabled(true);
        }
    }
}