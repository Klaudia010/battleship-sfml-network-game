#include "MenuFlow.h"

#include "GameReset.h"
#include "LocalGameSaveManager.h"

namespace {

std::string phaseToTextLocal(GamePhase phase) {
    switch (phase) {
        case GamePhase::Player1Setup: return "Player 1 Setup";
        case GamePhase::Player2Setup: return "Player 2 Setup";
        case GamePhase::WaitingForOpponent: return "Waiting for Opponent";
        case GamePhase::Battle: return "Battle";
        case GamePhase::Finished: return "Finished";
        default: return "Unknown Phase";
    }
}

std::string battleTurnToTextLocal(BattleTurn turn) {
    switch (turn) {
        case BattleTurn::Player1: return "Player 1 turn";
        case BattleTurn::Player2: return "Player 2 turn";
        default: return "Unknown turn";
    }
}

} // namespace

void handleMenuEvent(
    Menu& mainMenu,
    GameMode& gameMode,
    GamePhase& phase,
    BattleTurn& currentTurn,
    FleetLayout& player1Layout,
    FleetLayout& player2Layout,
    bool& player1Ready,
    bool& player2Ready,
    GameBoard& playerLogicBoard,
    GameBoard& enemyLogicBoard,
    Board& playerBoard,
    Board& enemyBoard,
    sf::RenderWindow& window,
    const sf::Event& event,
    const StatusUpdater& updateStatus
) {
    mainMenu.setResumeAvailable(LocalGameSaveManager::hasSave());

    GameMode selectedMode = mainMenu.handleEvents(window, event);

    if (selectedMode == GameMode::Menu) {
        window.setTitle("Statki - Project | Menu");
        return;
    }

    gameMode = selectedMode;

    // If the player selected Local mode, check if they want to resume a saved game or start a new one.
    if (gameMode == GameMode::Local) {
        bool resumeLocal = mainMenu.consumeResumeLocalRequested();

        if (resumeLocal) {
            auto savedGame = LocalGameSaveManager::load();

            if (savedGame.has_value() && savedGame->hasSavedGame) {
                const LocalGameSave& save = *savedGame;

                phase = save.phase;
                currentTurn = save.currentTurn;
                player1Ready = save.player1Ready;
                player2Ready = save.player2Ready;

                player1Layout = save.player1Layout;
                player2Layout = save.player2Layout;

                bool okPlayerLogic = playerLogicBoard.importSnapshot(save.playerLogic);
                bool okEnemyLogic = enemyLogicBoard.importSnapshot(save.enemyLogic);

                playerBoard.importViewSnapshot(save.playerBoardView);
                enemyBoard.importViewSnapshot(save.enemyBoardView);

                if (!okPlayerLogic || !okEnemyLogic) {
                    resetGameState(
                        phase,
                        currentTurn,
                        player1Layout,
                        player2Layout,
                        player1Ready,
                        player2Ready,
                        playerLogicBoard,
                        enemyLogicBoard,
                        playerBoard,
                        enemyBoard
                    );

                    FleetLayout emptyLayout;
                    enemyBoard.importFleetLayout(emptyLayout);

                    playerBoard.setShipsVisible(true);
                    enemyBoard.setShipsVisible(false);

                    updateStatus("Setup", "Failed to load saved game.", "Starting a new local game.");
                    window.setTitle("Statki - Project | " + phaseToTextLocal(phase));
                }
                else {
                    if (phase == GamePhase::Player1Setup) {
                        updateStatus("Setup", "Player 1 places ships.", "Press Ready when done.");
                        window.setTitle("Statki - Project | " + phaseToTextLocal(phase));
                    }
                    else if (phase == GamePhase::Player2Setup) {
                        updateStatus("Setup", "Player 2 places ships.", "Press Ready when done.");
                        window.setTitle("Statki - Project | " + phaseToTextLocal(phase));
                    }
                    else if (phase == GamePhase::WaitingForOpponent) {
                        updateStatus("Ready", "Both players are ready.", "Press Start Game.");
                        window.setTitle("Statki - Project | " + phaseToTextLocal(phase));
                    }
                    else if (phase == GamePhase::Battle) {
                        if (currentTurn == BattleTurn::Player1) {
                            updateStatus("Player 1 turn", "Game resumed.", "Shoot on the RIGHT board.");
                        } else {
                            updateStatus("Player 2 turn", "Game resumed.", "Shoot on the LEFT board.");
                        }

                        window.setTitle("Statki - Project | Battle | " + battleTurnToTextLocal(currentTurn));
                    }
                    else if (phase == GamePhase::Finished) {
                        if (enemyLogicBoard.areAllShipsSunk()) {
                            updateStatus("Game Over", "Player 1 wins!", "All enemy ships are sunk.");
                        }
                        else if (playerLogicBoard.areAllShipsSunk()) {
                            updateStatus("Game Over", "Player 2 wins!", "All player ships are sunk.");
                        }
                        else {
                            updateStatus("Game Over", "Saved finished game resumed.", "");
                        }

                        window.setTitle("Statki - Project | Finished");
                    }
                }
            }
            // If loading the saved game failed, reset to initial state and start a new game.
            else {
                resetGameState(
                    phase,
                    currentTurn,
                    player1Layout,
                    player2Layout,
                    player1Ready,
                    player2Ready,
                    playerLogicBoard,
                    enemyLogicBoard,
                    playerBoard,
                    enemyBoard
                );

                FleetLayout emptyLayout;
                enemyBoard.importFleetLayout(emptyLayout);

                playerBoard.setShipsVisible(true);
                enemyBoard.setShipsVisible(false);

                updateStatus("Setup", "No saved game found.", "Starting a new local game.");
                window.setTitle("Statki - Project | " + phaseToTextLocal(phase));
            }
        }
        // If the player didn't choose to resume, start a new game with the initial state.
        else {
            LocalGameSaveManager::clear();

            resetGameState(
                phase,
                currentTurn,
                player1Layout,
                player2Layout,
                player1Ready,
                player2Ready,
                playerLogicBoard,
                enemyLogicBoard,
                playerBoard,
                enemyBoard
            );

            FleetLayout emptyLayout;
            enemyBoard.importFleetLayout(emptyLayout);

            playerBoard.setShipsVisible(true);
            enemyBoard.setShipsVisible(false);

            updateStatus("Setup", "Player 1 places ships.", "Press Ready when done.");
            window.setTitle("Statki - Project | " + phaseToTextLocal(phase));
        }
    }
    else if (gameMode == GameMode::HowToPlay) {
        window.setTitle("Statki - Project | How To Play");
    }
    else if (gameMode == GameMode::Network) {
        window.setTitle("Statki - Project | Network Game");
    }
}

void handleTutorialEvent(
    Tutorial& tutorial,
    GameMode& gameMode,
    sf::RenderWindow& window,
    const sf::Event& event
) {
    GameMode selectedMode = tutorial.handleEvents(window, event);
    window.setTitle("Statki - Project | How To Play");

    if (selectedMode != GameMode::HowToPlay) {
        gameMode = selectedMode;

        if (gameMode == GameMode::Menu) {
            window.setTitle("Statki - Project | Menu");
        }
    }
}

// Handle SFML events specific to the network setup screen, such as button clicks and network configuration.
void handleNetworkSetupEvent(
    NetworkSetup& networkSetup,
    GameMode& gameMode,
    GamePhase& phase,
    BattleTurn& currentTurn,
    FleetLayout& player1Layout,
    FleetLayout& player2Layout,
    bool& player1Ready,
    bool& player2Ready,
    bool& networkStartRequested,
    bool& networkPlayAgainRequested,
    GameBoard& playerLogicBoard,
    GameBoard& enemyLogicBoard,
    Board& playerBoard,
    Board& enemyBoard,
    sf::RenderWindow& window,
    const sf::Event& event,
    const StatusUpdater& updateStatus,
    const std::function<void()>& resetNetworkView,
    const std::function<void()>& updateNetworkTitle
) {
    GameMode selectedMode = networkSetup.handleEvents(window, event);
    window.setTitle("Statki - Project | Network Game");

    // If the player selected Network Game mode, initialize the game state for a new network game and start receiving network messages.
    if (selectedMode == GameMode::NetworkGame) {
        gameMode = GameMode::NetworkGame;

        resetGameState(
            phase,
            currentTurn,
            player1Layout,
            player2Layout,
            player1Ready,
            player2Ready,
            playerLogicBoard,
            enemyLogicBoard,
            playerBoard,
            enemyBoard
        );

        player1Ready = false;
        player2Ready = false;
        networkStartRequested = false;
        networkPlayAgainRequested = false;

        phase = GamePhase::Player1Setup;
        currentTurn = BattleTurn::Player1;

        resetNetworkView();
        networkSetup.resetMatchFlags();
        networkSetup.setLogicBoards(playerLogicBoard, enemyLogicBoard);

        networkSetup.bindMatchState(
            phase,
            currentTurn,
            player1Ready,
            player2Ready,
            networkStartRequested,
            networkPlayAgainRequested,
            playerBoard,
            enemyBoard
        );
        
        networkSetup.startReceiving();
        updateNetworkTitle();
        updateStatus("Setup", "Place your ships.", "Press Ready when done.");
        return;
    }

    if (selectedMode != GameMode::Network) {
        gameMode = selectedMode;

        if (gameMode == GameMode::Menu) {
            window.setTitle("Statki - Project | Menu");
        }
        else if (gameMode == GameMode::HowToPlay) {
            window.setTitle("Statki - Project | How To Play");
        }
    }
}

void drawMenuScreen(Menu& mainMenu, sf::RenderWindow& window) {
    mainMenu.update(window);
    mainMenu.draw(window);
}

void drawTutorialScreen(Tutorial& tutorial, sf::RenderWindow& window) {
    tutorial.update(window);
    tutorial.draw(window);
}

void drawNetworkSetupScreen(NetworkSetup& networkSetup, sf::RenderWindow& window) {
    networkSetup.draw(window);
}
