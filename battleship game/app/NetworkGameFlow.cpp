#include "NetworkGameFlow.h"

#include <iostream>

#include "../common/PacketType.h"
#include "GameReset.h"

namespace {

std::string shotResultToTextNetwork(ShotResult result) {
    switch (result) {
        case ShotResult::Miss: return "Miss";
        case ShotResult::Hit: return "Hit";
        case ShotResult::Sunk: return "Sunk";
        case ShotResult::AlreadyShot: return "Again";
        case ShotResult::Invalid: return "Invalid";
        default: return "Unknown";
    }
}

std::string coordinateToTextNetwork(int row, int col) {
    return std::string(1, static_cast<char>('A' + row)) + std::to_string(col + 1);
}

} // namespace

void handleNetworkGameEvent(
    GameMode& gameMode,
    GamePhase& phase,
    BattleTurn& currentTurn,
    bool& player1Ready,
    bool& networkStartRequested,
    bool& networkPlayAgainRequested,
    GameBoard& playerLogicBoard,
    Board& playerBoard,
    Board& enemyBoard,
    Button& btnRandomLeft,
    Button& btnReadyLeft,
    Button& btnStart,
    Button& btnPlayAgain,
    Button& btnBackMenu,
    NetworkSetup& networkSetup,
    sf::RenderWindow& window,
    const sf::Event& event,
    const NetworkStatusUpdater& updateStatus,
    const NetworkBoolCallback& isMyTurn,
    const NetworkVoidCallback& updateNetworkTitle,
    FleetLayout& player1Layout, 
    FleetLayout& player2Layout,
    bool& player2Ready,
    GameBoard& enemyLogicBoard
) {
    bool setupEditable = (phase == GamePhase::Player1Setup);

    if (btnBackMenu.isClicked(window, event)) {
        if (!networkSetup.isHost()) {
            sf::Packet leavePacket;
            leavePacket << static_cast<std::int32_t>(PacketType::LeaveMatch);
            (void)networkSetup.getSocket().send(leavePacket);
            sf::sleep(sf::milliseconds(150));
        } else {
            sf::Packet hostShutdownPacket;
            hostShutdownPacket << static_cast<std::int32_t>(PacketType::HostShutdown);
            (void)networkSetup.getSocket().send(hostShutdownPacket);
            sf::sleep(sf::milliseconds(150));
        }

        networkSetup.disconnect();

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

        gameMode = GameMode::Network;
        window.setTitle("Statki - Project | Network");
        return;
    }

    if (networkSetup.isWaitingForReconnect()) {
        return;
    }

    if (!networkSetup.isConnected() && !networkSetup.isWaitingForReconnect()) {
        return;
    }

    if (setupEditable) {
        playerBoard.handleEvents(event, window);
    }

    if (setupEditable) {
        if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
            if (keyPressed->code == sf::Keyboard::Key::R) {
                playerBoard.placeShipsRandomly();
                updateStatus("Setup", "Fleet randomized.", "Press Ready when done.");
            }
        }
    }

    if (setupEditable && btnRandomLeft.isClicked(window, event)) {
        playerBoard.placeShipsRandomly();
        updateStatus("Setup", "Fleet randomized.", "Press Ready when done.");
    }

    if (setupEditable && btnReadyLeft.isClicked(window, event) && !player1Ready) {
        auto myLayout = playerBoard.exportFleetLayout();

        playerLogicBoard.clear();
        playerLogicBoard.placeFleet(myLayout);

        player1Ready = true;

        sf::Packet readyPacket;
        readyPacket << std::int32_t(PacketType::Ready)
                    << static_cast<std::int32_t>(myLayout.ships.size());

        for (const auto& ship : myLayout.ships) {
            readyPacket << static_cast<std::int32_t>(ship.start.row)
                        << static_cast<std::int32_t>(ship.start.col)
                        << static_cast<std::int32_t>(ship.length)
                        << ship.horizontal;
        }

        if (networkSetup.getSocket().send(readyPacket) != sf::Socket::Status::Done) {
            std::cerr << "Failed to send Ready packet! Connection might be lost." << std::endl;
        }

        phase = GamePhase::WaitingForOpponent;
        updateNetworkTitle();
        updateStatus("Waiting", "Ready sent.", "Waiting for opponent.");
    }

    if (phase == GamePhase::WaitingForOpponent &&
        player1Ready &&
        networkSetup.isOpponentReady() &&
        btnStart.isClicked(window, event) &&
        !networkStartRequested) {

        sf::Packet startPacket;
        startPacket << std::int32_t(PacketType::StartGame);

        if (networkSetup.getSocket().send(startPacket) == sf::Socket::Status::Done) {
            networkStartRequested = true;
            updateStatus("Ready", "Start confirmed.", "Waiting for opponent to press Start Game.");
        } else {
            std::cerr << "Failed to send StartGame packet." << std::endl;
        }
    }

    if (phase == GamePhase::Battle) {
        if (const auto* mouseBtn = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (mouseBtn->button == sf::Mouse::Button::Left) {
                int r = 0;
                int c = 0;

                if (enemyBoard.getCellFromMouse(window, r, c)) {
                    if (isMyTurn()) {
                        if (enemyBoard.hasBattleMark(r, c)) {
                            updateStatus(
                                "Your turn",
                                "Already shot at " + coordinateToTextNetwork(r, c) + ".",
                                "Choose another target."
                            );
                        } else {
                            sf::Packet shotPacket;
                            shotPacket << static_cast<std::int32_t>(PacketType::Shot)
                                       << static_cast<std::int32_t>(r)
                                       << static_cast<std::int32_t>(c);

                            if (networkSetup.getSocket().send(shotPacket) == sf::Socket::Status::Done) {
                                currentTurn = networkSetup.isHost()
                                    ? BattleTurn::Player2
                                    : BattleTurn::Player1;
                                updateNetworkTitle();
                                updateStatus("Enemy turn", "Shot sent.", "Waiting for shot result.");
                            } else {
                                std::cerr << "Failed to send shot packet." << std::endl;
                            }
                        }
                    } else {
                        updateStatus("Enemy turn", "Wait for the opponent's move.", "");
                    }
                }
                else if (playerBoard.getCellFromMouse(window, r, c)) {
                    if (isMyTurn()) {
                        updateStatus("Your turn", "Wrong board selected.", "Shoot on the RIGHT board.");
                    }
                }
            }
        }
    }

    if (phase == GamePhase::Finished &&
        btnPlayAgain.isClicked(window, event) &&
        !networkPlayAgainRequested) {

        sf::Packet playAgainPacket;
        playAgainPacket << std::int32_t(PacketType::PlayAgain);

        if (networkSetup.getSocket().send(playAgainPacket) == sf::Socket::Status::Done) {
            networkPlayAgainRequested = true;
            updateStatus("Play Again", "Replay confirmed.", "Waiting for opponent.");
        } else {
            std::cerr << "Failed to send PlayAgain packet." << std::endl;
        }
    }
}

void updateNetworkGame(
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
    NetworkSetup& networkSetup,
    sf::RenderWindow& window,
    const NetworkStatusUpdater& updateStatus,
    const NetworkBoolCallback& isMyTurn,
    const NetworkVoidCallback& resetNetworkView,
    const NetworkVoidCallback& updateNetworkTitle
) {
    playerBoard.update(window);
    enemyBoard.update(window);

    playerBoard.setShipsVisible(true);
    enemyBoard.setShipsVisible(false);

    NetworkSetup::SyncStateData syncState;
    if (networkSetup.consumeIncomingSyncState(syncState)) {
        phase = syncState.phase;
        currentTurn = syncState.currentTurn;

        player1Ready = syncState.player1Ready;
        player2Ready = syncState.player2Ready;
        networkStartRequested = syncState.networkStartRequested;
        networkPlayAgainRequested = syncState.networkPlayAgainRequested;

        networkSetup.applyIncomingSyncFlags(syncState);

        playerBoard.importViewSnapshot(syncState.playerBoardView);
        enemyBoard.importViewSnapshot(syncState.enemyBoardView);

        // rebuild local own-board logic from restored player board
        playerLogicBoard.clear();
        playerLogicBoard.placeFleet(syncState.playerBoardView.fleet);

        for (int r = 0; r < 10; ++r) {
            for (int c = 0; c < 10; ++c) {
                auto mark = syncState.playerBoardView.marks[r][c];
                if (mark == BoardMarkSnapshot::Miss ||
                    mark == BoardMarkSnapshot::Hit ||
                    mark == BoardMarkSnapshot::Sunk) {
                    playerLogicBoard.applyShot({r, c});
                }
            }
        }

        updateNetworkTitle();
        if (currentTurn == BattleTurn::Player2)
            updateStatus("Reconnected", "Game state restored.", "Your turn.");
        else
            updateStatus("Reconnected", "Game state restored.", "Wait for your turn.");
        
    }

    if (networkSetup.isWaitingForReconnect()) {
        static std::string activeReconnectMsg = "Waiting for reconnect..."; 
        std::string newNetworkMsg;
        
        if (networkSetup.getPendingStatusText(newNetworkMsg)) {
            activeReconnectMsg = newNetworkMsg; 
        }

        updateStatus(
            "Client disconnected.",
            activeReconnectMsg,
            "Game paused."
        );

        playerBoard.clearHover();
        enemyBoard.clearHover();
        return;
    }

    if (networkSetup.isReconnectedSuccessfully() && networkSetup.isHost()) {
        
        networkSetup.setReconnectedSuccessfully(false);
        updateNetworkTitle();

        if (currentTurn == BattleTurn::Player1)
            updateStatus("Reconnected", "Game state restored.", "Your turn.");
        else
            updateStatus("Reconnected", "Game state restored.", "Wait for your turn.");

    }

    if (networkSetup.consumeReturnToLobbyRequested()) {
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

        networkSetup.resetMatchFlags();

        gameMode = GameMode::Network;
        window.setTitle("Statki - Project | Network");
        return;
    }

    if (!networkSetup.isConnected()) {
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

        networkSetup.resetMatchFlags();

        gameMode = GameMode::Network;
        window.setTitle("Statki - Project | Network");
        return;
    }

    if (phase == GamePhase::WaitingForOpponent) {
        if (player1Ready && networkSetup.isOpponentReady()) {
            if (networkStartRequested && networkSetup.isOpponentStartRequested()) {
                playerBoard.clearBattleMarks();
                enemyBoard.clearBattleMarks();

                playerBoard.clearHover();
                enemyBoard.clearHover();

                playerBoard.clearSelectedCell();
                enemyBoard.clearSelectedCell();

                phase = GamePhase::Battle;
                currentTurn = BattleTurn::Player1;
                updateNetworkTitle();

                if (isMyTurn()) {
                    updateStatus("Your turn", "Battle started.", "Shoot on the RIGHT board.");
                } else {
                    updateStatus("Enemy turn", "Battle started.", "Wait for the opponent's move.");
                }
            }
            else if (networkStartRequested) {
                updateStatus("Ready", "Start confirmed.", "Waiting for opponent.");
            }
            else {
                updateStatus("Ready", "Both players are ready.", "Press Start Game.");
            }
        }
        else {
            updateStatus("Waiting", "Ready sent.", "Waiting for opponent.");
        }
    }

    if (phase == GamePhase::Battle) {
        auto incoming = networkSetup.getIncomingShot();
        if (incoming.pending) {
            Coordinate target{ incoming.r, incoming.c };
            ShotResult result = playerLogicBoard.applyShot(target);

            std::vector<Coordinate> sunkCells;
            if (result == ShotResult::Miss || result == ShotResult::Hit) {
                playerBoard.setBattleMark(incoming.r, incoming.c, result);
            }
            else if (result == ShotResult::Sunk) {
                sunkCells = playerLogicBoard.getShipCells(target);

                for (const auto& cell : sunkCells) {
                    playerBoard.setBattleMark(cell.row, cell.col, ShotResult::Sunk);
                }
            }

            sf::Packet resultPacket;
            resultPacket << static_cast<std::int32_t>(PacketType::Result)
                         << static_cast<std::int32_t>(result)
                         << static_cast<std::int32_t>(incoming.r)
                         << static_cast<std::int32_t>(incoming.c)
                         << static_cast<std::int32_t>(sunkCells.size());

            for (const auto& cell : sunkCells) {
                resultPacket << static_cast<std::int32_t>(cell.row)
                             << static_cast<std::int32_t>(cell.col);
            }

            if (networkSetup.getSocket().send(resultPacket) != sf::Socket::Status::Done) {
                std::cerr << "Failed to send result packet." << std::endl;
            }

            currentTurn = networkSetup.isHost() ? BattleTurn::Player1 : BattleTurn::Player2;
            updateNetworkTitle();

            std::string enemyShotText =
                "Opponent shot " + coordinateToTextNetwork(incoming.r, incoming.c) +
                " -> " + shotResultToTextNetwork(result);

            if (playerLogicBoard.areAllShipsSunk()) {
                sf::Packet gameOverPacket;
                gameOverPacket << std::int32_t(PacketType::GameOver);
                networkSetup.getSocket().send(gameOverPacket);

                phase = GamePhase::Finished;
                updateNetworkTitle();
                updateStatus("Game Over", "You lose!", "All your ships are sunk.");
            } else {
                updateStatus("Your turn", enemyShotText, "Shoot on the RIGHT board.");
            }
        }

        auto netResult = networkSetup.getIncomingResult();
        if (netResult.pending) {
            ShotResult res = static_cast<ShotResult>(netResult.res);

            if (res == ShotResult::Miss || res == ShotResult::Hit) {
                enemyBoard.setBattleMark(netResult.r, netResult.c, res);
            }
            else if (res == ShotResult::Sunk) {
                for (int i = 0; i < netResult.sunkCount; ++i) {
                    enemyBoard.setBattleMark(
                        netResult.sunkRows[i],
                        netResult.sunkCols[i],
                        ShotResult::Sunk
                    );
                }
            }

            currentTurn = networkSetup.isHost() ? BattleTurn::Player2 : BattleTurn::Player1;
            updateNetworkTitle();

            std::string myShotText =
                "Shot " + coordinateToTextNetwork(netResult.r, netResult.c) +
                " -> " + shotResultToTextNetwork(res);

            updateStatus("Enemy turn", myShotText, "Wait for the opponent's move.");
        }

        if (phase == GamePhase::Battle && networkSetup.isOpponentGameOver()) {
            phase = GamePhase::Finished;
            updateNetworkTitle();
            updateStatus("Game Over", "You win!", "All enemy ships are sunk.");
        }

        if (isMyTurn()) {
            enemyBoard.updateHover(window);
        } else {
            enemyBoard.clearHover();
        }

        playerBoard.clearHover();
    }
    else {
        playerBoard.clearHover();
        enemyBoard.clearHover();
    }

    if (phase == GamePhase::Finished) {
        playerBoard.clearHover();
        enemyBoard.clearHover();

        if (networkPlayAgainRequested && networkSetup.isOpponentPlayAgainRequested()) {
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
            updateNetworkTitle();
            updateStatus("Setup", "Place your ships.", "Press Ready when done.");
        }
        else if (networkPlayAgainRequested) {
            updateStatus("Play Again", "Replay confirmed.", "Waiting for opponent.");
        }
        else if (networkSetup.isOpponentPlayAgainRequested()) {
            updateStatus("Play Again", "Opponent wants to play again.", "Press Play Again to join.");
        }
    }
}

void drawNetworkGame(
    GamePhase phase,
    bool player1Ready,
    Board& playerBoard,
    Board& enemyBoard,
    Button& btnRandomLeft,
    Button& btnReadyLeft,
    Button& btnStart,
    Button& btnPlayAgain,
    Button& btnBackMenu,
    StatusPanel& statusPanelLeft,
    StatusPanel& statusPanelRight,
    NetworkSetup& networkSetup,
    sf::RenderWindow& window
) {
    playerBoard.draw(window);
    enemyBoard.draw(window);

    if (phase == GamePhase::Player1Setup) {
        btnRandomLeft.draw(window);
        btnReadyLeft.draw(window);
        statusPanelRight.draw(window);
    }
    else if (phase == GamePhase::WaitingForOpponent) {
        if (player1Ready && networkSetup.isOpponentReady()) {
            btnStart.draw(window);
        }
        statusPanelLeft.draw(window);
    }
    else if (phase == GamePhase::Battle) {
        statusPanelLeft.draw(window);
    }
    else if (phase == GamePhase::Finished) {
        btnPlayAgain.draw(window);
        statusPanelLeft.draw(window);
    }

    btnBackMenu.draw(window);
}
