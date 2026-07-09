#include "AppHelpers.h"
#include "GameReset.h"

/// Initialize the application context and reset the game state.
void initializeApp(AppContext& app) {
    resetGameState(
        app.state.phase,
        app.state.currentTurn,
        app.state.player1Layout,
        app.state.player2Layout,
        app.state.player1Ready,
        app.state.player2Ready,
        app.logic.playerLogicBoard,
        app.logic.enemyLogicBoard,
        app.ui.playerBoard,
        app.ui.enemyBoard
    );

    FleetLayout emptyLayout;
    app.ui.enemyBoard.importFleetLayout(emptyLayout);

    app.ui.playerBoard.setShipsVisible(true);
    app.ui.enemyBoard.setShipsVisible(false);
}

/// Update the visible status panels based on current game mode and phase.
void updateStatus(
    AppContext& app,
    const std::string& title,
    const std::string& message,
    const std::string& detail
) {
    auto& state = app.state;
    auto& ui = app.ui;

    ui.statusPanelLeft.setTitle("");
    ui.statusPanelLeft.setMessage("");
    ui.statusPanelLeft.setDetail("");

    ui.statusPanelRight.setTitle("");
    ui.statusPanelRight.setMessage("");
    ui.statusPanelRight.setDetail("");

    if (state.gameMode == GameMode::Local) {
        if (state.phase == GamePhase::Player1Setup) {
            ui.statusPanelRight.setTitle(title);
            ui.statusPanelRight.setMessage(message);
            ui.statusPanelRight.setDetail(detail);
        }
        else if (state.phase == GamePhase::Player2Setup) {
            ui.statusPanelLeft.setTitle(title);
            ui.statusPanelLeft.setMessage(message);
            ui.statusPanelLeft.setDetail(detail);
        }
        else if (state.phase == GamePhase::Battle) {
            if (state.currentTurn == BattleTurn::Player1) {
                ui.statusPanelLeft.setTitle(title);
                ui.statusPanelLeft.setMessage(message);
                ui.statusPanelLeft.setDetail(detail);
            } else {
                ui.statusPanelRight.setTitle(title);
                ui.statusPanelRight.setMessage(message);
                ui.statusPanelRight.setDetail(detail);
            }
        }
        else {
            ui.statusPanelLeft.setTitle(title);
            ui.statusPanelLeft.setMessage(message);
            ui.statusPanelLeft.setDetail(detail);
        }
    }
    else {
        if (state.gameMode == GameMode::NetworkGame &&
            state.phase == GamePhase::Player1Setup) {
            ui.statusPanelRight.setTitle(title);
            ui.statusPanelRight.setMessage(message);
            ui.statusPanelRight.setDetail(detail);
        } else {
            ui.statusPanelLeft.setTitle(title);
            ui.statusPanelLeft.setMessage(message);
            ui.statusPanelLeft.setDetail(detail);
        }
    }
}

/// Determine whether the local player currently has the turn in a network game.
bool isMyTurn(const AppContext& app) {
    return (app.ui.networkSetup.isHost() && app.state.currentTurn == BattleTurn::Player1) ||
           (!app.ui.networkSetup.isHost() && app.state.currentTurn == BattleTurn::Player2);
}

/// Reset the network game view and hide opponent ships until battle begins.
void resetNetworkView(AppContext& app) {
    FleetLayout empty;
    app.ui.enemyBoard.importFleetLayout(empty);

    app.ui.playerBoard.clearBattleMarks();
    app.ui.enemyBoard.clearBattleMarks();

    app.ui.playerBoard.clearHover();
    app.ui.enemyBoard.clearHover();

    app.ui.playerBoard.clearSelectedCell();
    app.ui.enemyBoard.clearSelectedCell();

    app.ui.playerBoard.setShipsVisible(true);
    app.ui.enemyBoard.setShipsVisible(false);
}

/// Update the window title to reflect current network game status.
void updateNetworkTitle(const AppContext& app, sf::RenderWindow& window) {
    if (app.state.phase == GamePhase::Player1Setup) {
        window.setTitle("Statki - Project | Network Setup");
    }
    else if (app.state.phase == GamePhase::WaitingForOpponent) {
        window.setTitle("Statki - Project | Waiting for Opponent");
    }
    else if (app.state.phase == GamePhase::Battle) {
        window.setTitle(
            std::string("Statki - Project | ") +
            (isMyTurn(app) ? "Your Turn!" : "Enemy Turn!")
        );
    }
    else if (app.state.phase == GamePhase::Finished) {
        window.setTitle("Statki - Project | Finished");
    }
    else {
        window.setTitle("Statki - Project | Network Game");
    }
}