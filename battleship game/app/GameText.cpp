#include "GameText.h"

// Convert BattleTurn enum to a user-friendly string representation.
std::string battleTurnToText(BattleTurn turn) {
    switch (turn) {
        case BattleTurn::Player1: return "Player 1 turn";
        case BattleTurn::Player2: return "Player 2 turn";
        default: return "Unknown turn";
    }
}

// Convert GamePhase enum to a user-friendly string representation.
std::string phaseToText(GamePhase phase) {
    switch (phase) {
        case GamePhase::Player1Setup: return "Player 1 Setup";
        case GamePhase::Player2Setup: return "Player 2 Setup";
        case GamePhase::WaitingForOpponent: return "Waiting for Opponent";
        case GamePhase::Battle: return "Battle";
        case GamePhase::Finished: return "Finished";
        default: return "Unknown Phase";
    }
}

// Convert ShotResult enum to a user-friendly string representation.
std::string shotResultToText(ShotResult result) {
    switch (result) {
        case ShotResult::Miss: return "Miss";
        case ShotResult::Hit: return "Hit";
        case ShotResult::Sunk: return "Sunk";
        case ShotResult::AlreadyShot: return "Again";
        case ShotResult::Invalid: return "Invalid";
        default: return "Unknown";
    }
}

// Convert board coordinates (row, col) to a user-friendly string representation (e.g., "A1", "B3").
std::string coordinateToText(int row, int col) {
    return std::string(1, static_cast<char>('A' + row)) + std::to_string(col + 1);
}