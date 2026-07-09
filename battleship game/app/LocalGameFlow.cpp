#include "LocalGameFlow.h"

#include <iostream>

#include "GameReset.h"
#include "LocalGameSaveManager.h"
#include "LocalSaveHelpers.h"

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

std::string shotResultToTextLocal(ShotResult result) {
    switch (result) {
        case ShotResult::Miss: return "Miss";
        case ShotResult::Hit: return "Hit";
        case ShotResult::Sunk: return "Sunk";
        case ShotResult::AlreadyShot: return "Again";
        case ShotResult::Invalid: return "Invalid";
        default: return "Unknown";
    }
}

std::string coordinateToTextLocal(int row, int col) {
    return std::string(1, static_cast<char>('A' + row)) + std::to_string(col + 1);
}

} // namespace

void handleLocalEvent(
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
    Button& btnRandomLeft,
    Button& btnReadyLeft,
    Button& btnRandomRight,
    Button& btnReadyRight,
    Button& btnStart,
    Button& btnPlayAgain,
    Button& btnBackMenu,
    sf::RenderWindow& window,
    const sf::Event& event,
    const LocalStatusUpdater& updateStatus
) {
    if (btnBackMenu.isClicked(window, event)) {
        LocalGameSaveManager::save(
            buildLocalGameSave(
                phase,
                currentTurn,
                player1Ready,
                player2Ready,
                player1Layout,
                player2Layout,
                playerLogicBoard,
                enemyLogicBoard,
                playerBoard,
                enemyBoard
            )
        );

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

        gameMode = GameMode::Menu;
        window.setTitle("Statki - Project | Menu");
        updateStatus("Setup", "Player 1 places ships.", "Press Ready when done.");
        return;
    }

    // Determine if we are in a setup phase and which board/buttons are active for interaction
    bool setupEditable =
        (phase == GamePhase::Player1Setup || phase == GamePhase::Player2Setup);

    Board& activeSetupBoard =
        (phase == GamePhase::Player1Setup) ? playerBoard : enemyBoard;

    Button& activeRandomButton =
        (phase == GamePhase::Player1Setup) ? btnRandomLeft : btnRandomRight;

    Button& activeReadyButton =
        (phase == GamePhase::Player1Setup) ? btnReadyLeft : btnReadyRight;

    if (setupEditable) {
        activeSetupBoard.handleEvents(event, window);
    }

    // Handle randomize and ready button clicks during setup phases using keyboard shortcuts - randomize with 'R' key
    if (setupEditable) {
        if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
            if (keyPressed->code == sf::Keyboard::Key::R) {
                activeSetupBoard.placeShipsRandomly();

                if (phase == GamePhase::Player1Setup) {
                    updateStatus("Setup", "Player 1 fleet randomized.", "Press Ready when done.");
                } else if (phase == GamePhase::Player2Setup) {
                    updateStatus("Setup", "Player 2 fleet randomized.", "Press Ready when done.");
                }
            }
        }
    }

    // Handle randomize and ready button clicks during setup phases using button - randomize 
    if (setupEditable && activeRandomButton.isClicked(window, event)) {
        activeSetupBoard.placeShipsRandomly();

        if (phase == GamePhase::Player1Setup) {
            updateStatus("Setup", "Player 1 fleet randomized.", "Press Ready when done.");
        } else if (phase == GamePhase::Player2Setup) {
            updateStatus("Setup", "Player 2 fleet randomized.", "Press Ready when done.");
        }
    }

    // Handle ready button click to save layout and transition phases
    if (setupEditable && activeReadyButton.isClicked(window, event)) {
        auto layout = activeSetupBoard.exportFleetLayout();

        if (phase == GamePhase::Player1Setup) {
            player1Layout = layout;
            player1Ready = true;
            phase = GamePhase::Player2Setup;
            window.setTitle("Statki - Project | " + phaseToTextLocal(phase));

            updateStatus("Setup", "Player 1 layout saved.", "Player 2 places ships now.");

            std::cout << "Player 1 layout saved." << std::endl;
            std::cout << "Now Player 2 can place ships." << std::endl;
            std::cout << "-----------------------------" << std::endl;

            playerBoard.importFleetLayout(FleetLayout{});
            playerBoard.setShipsVisible(false);

            enemyBoard.placeShipsRandomly();
            enemyBoard.setShipsVisible(true);
        }
        else if (phase == GamePhase::Player2Setup) {
            player2Layout = layout;
            player2Ready = true;
            phase = GamePhase::WaitingForOpponent;
            window.setTitle("Statki - Project | " + phaseToTextLocal(phase));

            updateStatus("Ready", "Both players are ready.", "Press Start Game.");

            std::cout << "Player 2 layout saved." << std::endl;
            std::cout << "Both players are ready." << std::endl;
            std::cout << "Game can start in the next step." << std::endl;
            std::cout << "-----------------------------" << std::endl;

            playerBoard.setShipsVisible(false);
            enemyBoard.setShipsVisible(false);
        }
    }

    // Handle start game button click to transition to battle phase
    if (phase == GamePhase::WaitingForOpponent && btnStart.isClicked(window, event)) {
        bool loadedPlayer = playerLogicBoard.placeFleet(player1Layout);
        bool loadedEnemy = enemyLogicBoard.placeFleet(player2Layout);

        if (!loadedPlayer || !loadedEnemy) {
            updateStatus("Error", "Failed to load fleet layout.", "Try setting up again.");

            std::cout << "Failed to load one of the fleets into logic boards." << std::endl;
            std::cout << "-----------------------------" << std::endl;
        } else {
            playerBoard.importFleetLayout(player1Layout);
            enemyBoard.importFleetLayout(player2Layout);

            playerBoard.clearBattleMarks();
            enemyBoard.clearBattleMarks();

            playerBoard.clearHover();
            enemyBoard.clearHover();

            playerBoard.clearSelectedCell();
            enemyBoard.clearSelectedCell();

            phase = GamePhase::Battle;
            currentTurn = BattleTurn::Player1;

            window.setTitle("Statki - Project | Battle | " + battleTurnToTextLocal(currentTurn));
            updateStatus("Player 1 turn", "Battle started.", "Shoot on the RIGHT board.");

            std::cout << "Battle phase started." << std::endl;
            std::cout << "Player 1 begins." << std::endl;
            std::cout << "-----------------------------" << std::endl;
        }
    }

    // Handle shooting during battle phase based on mouse clicks on the correct board for the current turn
    if (phase == GamePhase::Battle) {
        if (const auto* mouseBtn = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (mouseBtn->button == sf::Mouse::Button::Left) {
                int row = 0;
                int col = 0;

                if (currentTurn == BattleTurn::Player1) {
                    if (enemyBoard.getCellFromMouse(window, row, col)) {
                        Coordinate target{ row, col };
                        ShotResult result = enemyLogicBoard.applyShot(target);

                        std::string shotText =
                            "Player 1 shot " + coordinateToTextLocal(row, col) +
                            " -> " + shotResultToTextLocal(result);

                        if (result == ShotResult::Miss || result == ShotResult::Hit) {
                            enemyBoard.setBattleMark(row, col, result);
                        }
                        else if (result == ShotResult::Sunk) {
                            auto sunkCells = enemyLogicBoard.getShipCells(target);
                            for (const auto& cell : sunkCells) {
                                enemyBoard.setBattleMark(cell.row, cell.col, ShotResult::Sunk);
                            }
                        }

                        std::cout << "Player 1 shoots: row " << row
                                  << ", col " << col
                                  << " -> " << shotResultToTextLocal(result) << std::endl;

                        if (enemyLogicBoard.areAllShipsSunk()) {
                            phase = GamePhase::Finished;
                            window.setTitle("Statki - Project | Finished");
                            playerBoard.setShipsVisible(true);
                            enemyBoard.setShipsVisible(true);
                            enemyBoard.clearHover();

                            updateStatus("Game Over", "Player 1 wins!", "All enemy ships are sunk.");

                            std::cout << "Player 1 wins! All enemy ships are sunk." << std::endl;
                            std::cout << "-----------------------------" << std::endl;
                        }
                        else if (result != ShotResult::AlreadyShot && result != ShotResult::Invalid) {
                            currentTurn = BattleTurn::Player2;
                            window.setTitle("Statki - Project | Battle | " + battleTurnToTextLocal(currentTurn));
                            updateStatus("Player 2 turn", shotText, "Shoot on the LEFT board.");

                            std::cout << "Now it is Player 2 turn." << std::endl;
                        }
                        else {
                            updateStatus("Player 1 turn", shotText, "Choose another target.");
                        }
                    }
                    else if (playerBoard.getCellFromMouse(window, row, col)) {
                        updateStatus("Player 1 turn", "Wrong board selected.", "Shoot on the RIGHT board.");
                        std::cout << "It is Player 1 turn. Shoot at the RIGHT board." << std::endl;
                    }
                }
                else {
                    if (playerBoard.getCellFromMouse(window, row, col)) {
                        Coordinate target{ row, col };
                        ShotResult result = playerLogicBoard.applyShot(target);

                        std::string shotText =
                            "Player 2 shot " + coordinateToTextLocal(row, col) +
                            " -> " + shotResultToTextLocal(result);

                        if (result == ShotResult::Miss || result == ShotResult::Hit) {
                            playerBoard.setBattleMark(row, col, result);
                        }
                        else if (result == ShotResult::Sunk) {
                            auto sunkCells = playerLogicBoard.getShipCells(target);
                            for (const auto& cell : sunkCells) {
                                playerBoard.setBattleMark(cell.row, cell.col, ShotResult::Sunk);
                            }
                        }

                        std::cout << "Player 2 shoots: row " << row
                                  << ", col " << col
                                  << " -> " << shotResultToTextLocal(result) << std::endl;

                        if (playerLogicBoard.areAllShipsSunk()) {
                            phase = GamePhase::Finished;
                            window.setTitle("Statki - Project | Finished");
                            playerBoard.setShipsVisible(true);
                            enemyBoard.setShipsVisible(true);
                            playerBoard.clearHover();

                            updateStatus("Game Over", "Player 2 wins!", "All player ships are sunk.");

                            std::cout << "Player 2 wins! All player ships are sunk." << std::endl;
                            std::cout << "-----------------------------" << std::endl;
                        }
                        else if (result != ShotResult::AlreadyShot && result != ShotResult::Invalid) {
                            currentTurn = BattleTurn::Player1;
                            window.setTitle("Statki - Project | Battle | " + battleTurnToTextLocal(currentTurn));
                            updateStatus("Player 1 turn", shotText, "Shoot on the RIGHT board.");

                            std::cout << "Now it is Player 1 turn." << std::endl;
                        }
                        else {
                            updateStatus("Player 2 turn", shotText, "Choose another target.");
                        }
                    }
                    else if (enemyBoard.getCellFromMouse(window, row, col)) {
                        updateStatus("Player 2 turn", "Wrong board selected.", "Shoot on the LEFT board.");
                        std::cout << "It is Player 2 turn. Shoot at the LEFT board." << std::endl;
                    }
                }
            }
        }
    }

    if (phase == GamePhase::Finished && btnPlayAgain.isClicked(window, event)) {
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

        window.setTitle("Statki - Project | " + phaseToTextLocal(phase));
        updateStatus("Setup", "Player 1 places ships.", "Press Ready when done.");

        std::cout << "Game restarted." << std::endl;
        std::cout << "Player 1 can place ships again." << std::endl;
        std::cout << "-----------------------------" << std::endl;
    }
}

void updateLocalGame(
    GamePhase phase,
    BattleTurn currentTurn,
    Board& playerBoard,
    Board& enemyBoard,
    sf::RenderWindow& window
) {
    if (phase == GamePhase::Player1Setup) {
        playerBoard.update(window);
        playerBoard.setShipsVisible(true);
        enemyBoard.setShipsVisible(false);
    }
    else if (phase == GamePhase::Player2Setup) {
        enemyBoard.update(window);
        playerBoard.setShipsVisible(false);
        enemyBoard.setShipsVisible(true);
    }
    else {
        playerBoard.update(window);
        enemyBoard.update(window);

        if (phase == GamePhase::Battle) {
            playerBoard.setShipsVisible(false);
            enemyBoard.setShipsVisible(false);

            if (currentTurn == BattleTurn::Player1) {
                enemyBoard.updateHover(window);
                playerBoard.clearHover();
            } else {
                playerBoard.updateHover(window);
                enemyBoard.clearHover();
            }
        }
        else if (phase == GamePhase::Finished) {
            playerBoard.clearHover();
            enemyBoard.clearHover();
        }
        else {
            playerBoard.clearHover();
            enemyBoard.clearHover();
        }
    }
}

void drawLocalGame(
    GamePhase phase,
    BattleTurn currentTurn,
    Board& playerBoard,
    Board& enemyBoard,
    Button& btnRandomLeft,
    Button& btnReadyLeft,
    Button& btnRandomRight,
    Button& btnReadyRight,
    Button& btnStart,
    Button& btnPlayAgain,
    Button& btnBackMenu,
    StatusPanel& statusPanelLeft,
    StatusPanel& statusPanelRight,
    sf::RenderWindow& window
) {
    playerBoard.draw(window);
    enemyBoard.draw(window);

    if (phase == GamePhase::Player1Setup) {
        btnRandomLeft.draw(window);
        btnReadyLeft.draw(window);
        statusPanelRight.draw(window);
    }
    else if (phase == GamePhase::Player2Setup) {
        btnRandomRight.draw(window);
        btnReadyRight.draw(window);
        statusPanelLeft.draw(window);
    }
    else if (phase == GamePhase::WaitingForOpponent) {
        btnStart.draw(window);
        statusPanelLeft.draw(window);
    }
    else if (phase == GamePhase::Finished) {
        btnPlayAgain.draw(window);
        statusPanelLeft.draw(window);
    }
    else if (phase == GamePhase::Battle) {
        if (currentTurn == BattleTurn::Player1) {
            statusPanelLeft.draw(window);
        } else {
            statusPanelRight.draw(window);
        }
    }

    btnBackMenu.draw(window);
}