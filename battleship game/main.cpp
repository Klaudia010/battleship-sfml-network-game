#include <SFML/Graphics.hpp>
#include "Board.h"
#include "Button.h"
#include "common/GamePhase.h"
#include "common/GameMode.h"
#include "common/FleetLayout.h"
#include "common/BattleTurn.h"
#include "core/GameBoard.h"
#include "windows/Menu.h"
#include "windows/Tutorial.h"
#include "network/NetworkSetup.h"
#include "app/GameReset.h"
#include "app/StatusPanel.h"
#include "app/BoardInteraction.h"
#include "app/MenuFlow.h"
#include "app/LocalGameFlow.h"
#include "app/NetworkGameFlow.h"

const sf::Color BACKGROUND_COLOUR = sf::Color::Black;
const float WINDOW_WIDTH = 1000.f;
const float WINDOW_HEIGHT = 600.f;

int main() {
    auto window = sf::RenderWindow(
        sf::VideoMode({1000, 600}),
        "Statki - Project",
        sf::Style::Default
    );
    window.setFramerateLimit(60);
    sf::View view(sf::FloatRect({0.f, 0.f}, {WINDOW_WIDTH, WINDOW_HEIGHT}));
    window.setView(view);

    Button btnRandomLeft(50.f, 520.f, 195.f, 40.f, "Randomize");
    Button btnReadyLeft(255.f, 520.f, 195.f, 40.f, "Ready");

    Button btnRandomRight(550.f, 520.f, 195.f, 40.f, "Randomize");
    Button btnReadyRight(755.f, 520.f, 195.f, 40.f, "Ready");

    Button btnStart(410.f, 520.f, 180.f, 40.f, "Start Game");
    Button btnPlayAgain(410.f, 520.f, 180.f, 40.f, "Play Again");

    Button btnBackMenu(30.f, 20.f, 110.f, 32.f, "<- Menu");

    Board playerBoard(50.f, 100.f);
    Board enemyBoard(550.f, 100.f);

    StatusPanel statusPanelLeft(50.f, 515.f, 300.f, 75.f);
    StatusPanel statusPanelRight(650.f, 515.f, 300.f, 75.f);

    GameBoard playerLogicBoard;
    GameBoard enemyLogicBoard;

    Menu mainMenu({WINDOW_WIDTH, WINDOW_HEIGHT});
    Tutorial tutorial({WINDOW_WIDTH, WINDOW_HEIGHT});
    NetworkSetup networkSetup({WINDOW_WIDTH, WINDOW_HEIGHT});

    GamePhase phase = GamePhase::Player1Setup;
    GameMode gameMode = GameMode::Menu;
    BattleTurn currentTurn = BattleTurn::Player1;

    FleetLayout player1Layout;
    FleetLayout player2Layout;

    bool player1Ready = false;
    bool player2Ready = false;

    bool networkStartRequested = false;
    bool networkPlayAgainRequested = false;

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

    auto updateStatus = [&](const std::string& title,
                            const std::string& message,
                            const std::string& detail = "") {
        statusPanelLeft.setTitle("");
        statusPanelLeft.setMessage("");
        statusPanelLeft.setDetail("");

        statusPanelRight.setTitle("");
        statusPanelRight.setMessage("");
        statusPanelRight.setDetail("");

        if (gameMode == GameMode::Local) {
            if (phase == GamePhase::Player1Setup) {
                statusPanelRight.setTitle(title);
                statusPanelRight.setMessage(message);
                statusPanelRight.setDetail(detail);
            }
            else if (phase == GamePhase::Player2Setup) {
                statusPanelLeft.setTitle(title);
                statusPanelLeft.setMessage(message);
                statusPanelLeft.setDetail(detail);
            }
            else if (phase == GamePhase::Battle) {
                if (currentTurn == BattleTurn::Player1) {
                    statusPanelLeft.setTitle(title);
                    statusPanelLeft.setMessage(message);
                    statusPanelLeft.setDetail(detail);
                } else {
                    statusPanelRight.setTitle(title);
                    statusPanelRight.setMessage(message);
                    statusPanelRight.setDetail(detail);
                }
            }
            else {
                statusPanelLeft.setTitle(title);
                statusPanelLeft.setMessage(message);
                statusPanelLeft.setDetail(detail);
            }
        }
        else {
            if (gameMode == GameMode::NetworkGame && phase == GamePhase::Player1Setup) {
                statusPanelRight.setTitle(title);
                statusPanelRight.setMessage(message);
                statusPanelRight.setDetail(detail);
            } else {
                statusPanelLeft.setTitle(title);
                statusPanelLeft.setMessage(message);
                statusPanelLeft.setDetail(detail);
            }
        }
    };

    auto isMyTurn = [&]() {
        return (networkSetup.isHost() && currentTurn == BattleTurn::Player1) ||
               (!networkSetup.isHost() && currentTurn == BattleTurn::Player2);
    };

    auto resetNetworkView = [&]() {
        FleetLayout empty;
        enemyBoard.importFleetLayout(empty);

        playerBoard.clearBattleMarks();
        enemyBoard.clearBattleMarks();

        playerBoard.clearHover();
        enemyBoard.clearHover();

        playerBoard.clearSelectedCell();
        enemyBoard.clearSelectedCell();

        playerBoard.setShipsVisible(true);
        enemyBoard.setShipsVisible(false);
    };

    auto updateNetworkTitle = [&]() {
        if (phase == GamePhase::Player1Setup) {
            window.setTitle("Statki - Project | Network Setup");
        }
        else if (phase == GamePhase::WaitingForOpponent) {
            window.setTitle("Statki - Project | Waiting for Opponent");
        }
        else if (phase == GamePhase::Battle) {
            window.setTitle(
                std::string("Statki - Project | ") +
                (isMyTurn() ? "Your Turn!" : "Enemy Turn!")
            );
        }
        else if (phase == GamePhase::Finished) {
            window.setTitle("Statki - Project | Finished");
        }
        else {
            window.setTitle("Statki - Project | Network Game");
        }
    };

    updateStatus("Setup", "Player 1 places ships.", "Press Ready when done.");
    window.setTitle("Statki - Project | Menu");

    while (window.isOpen()) {
        if (auto arrowCursor = sf::Cursor::createFromSystem(sf::Cursor::Type::Arrow)) {
            window.setMouseCursor(*arrowCursor);
        }

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                continue;
            }

            if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                float windowRatio = static_cast<float>(resized->size.x) / resized->size.y;
                float viewRatio = 1000.f / 600.f;
                float sizeX = 1.f, sizeY = 1.f, posX = 0.f, posY = 0.f;

                if (windowRatio > viewRatio) {
                    sizeX = viewRatio / windowRatio;
                    posX = (1.f - sizeX) / 2.f;
                } else {
                    sizeY = windowRatio / viewRatio;
                    posY = (1.f - sizeY) / 2.f;
                }

                view.setViewport(sf::FloatRect({posX, posY}, {sizeX, sizeY}));
                window.setView(view);
            }

            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->code == sf::Keyboard::Key::Escape) {
                    window.close();
                    continue;
                }
            }

            if (gameMode == GameMode::Menu) {
                handleMenuEvent(
                    mainMenu,
                    gameMode,
                    phase,
                    currentTurn,
                    player1Layout,
                    player2Layout,
                    player1Ready,
                    player2Ready,
                    playerLogicBoard,
                    enemyLogicBoard,
                    playerBoard,
                    enemyBoard,
                    window,
                    *event,
                    updateStatus
                );
            }
            else if (gameMode == GameMode::HowToPlay) {
                handleTutorialEvent(
                    tutorial,
                    gameMode,
                    window,
                    *event
                );
            }
            else if (gameMode == GameMode::Local) {
                handleLocalEvent(
                    gameMode,
                    phase,
                    currentTurn,
                    player1Layout,
                    player2Layout,
                    player1Ready,
                    player2Ready,
                    playerLogicBoard,
                    enemyLogicBoard,
                    playerBoard,
                    enemyBoard,
                    btnRandomLeft,
                    btnReadyLeft,
                    btnRandomRight,
                    btnReadyRight,
                    btnStart,
                    btnPlayAgain,
                    btnBackMenu,
                    window,
                    *event,
                    updateStatus
                );
            }
            else if (gameMode == GameMode::Network) {
                handleNetworkSetupEvent(
                    networkSetup,
                    gameMode,
                    phase,
                    currentTurn,
                    player1Layout,
                    player2Layout,
                    player1Ready,
                    player2Ready,
                    networkStartRequested,
                    networkPlayAgainRequested,
                    playerLogicBoard,
                    enemyLogicBoard,
                    playerBoard,
                    enemyBoard,
                    window,
                    *event,
                    updateStatus,
                    resetNetworkView,
                    updateNetworkTitle
                );
            }
            else if (gameMode == GameMode::NetworkGame) {
                handleNetworkGameEvent(
                    gameMode,
                    phase,
                    currentTurn,
                    player1Ready,
                    networkStartRequested,
                    networkPlayAgainRequested,
                    playerLogicBoard,
                    playerBoard,
                    enemyBoard,
                    btnRandomLeft,
                    btnReadyLeft,
                    btnStart,
                    btnPlayAgain,
                    btnBackMenu,
                    networkSetup,
                    window,
                    *event,
                    updateStatus,
                    isMyTurn,
                    updateNetworkTitle,
                    player1Layout,
                    player2Layout,
                    player2Ready,
                    enemyLogicBoard
                );
            }
        }

        applySetupInteractionMode(gameMode, phase, playerBoard, enemyBoard);

        if (gameMode == GameMode::Local) {
            updateLocalGame(
                phase,
                currentTurn,
                playerBoard,
                enemyBoard,
                window
            );
        }
        else if (gameMode == GameMode::NetworkGame) {
            updateNetworkGame(
                gameMode,
                phase,
                currentTurn,
                player1Layout,
                player2Layout,
                player1Ready,
                player2Ready,
                networkStartRequested,
                networkPlayAgainRequested,
                playerLogicBoard,
                enemyLogicBoard,
                playerBoard,
                enemyBoard,
                networkSetup,
                window,
                updateStatus,
                isMyTurn,
                resetNetworkView,
                updateNetworkTitle
            );
        }

        window.clear(BACKGROUND_COLOUR);
        window.setView(view);

        if (gameMode == GameMode::Menu) {
            drawMenuScreen(mainMenu, window);
        }
        else if (gameMode == GameMode::HowToPlay) {
            drawTutorialScreen(tutorial, window);
        }
        else if (gameMode == GameMode::Network) {
            drawNetworkSetupScreen(networkSetup, window);
        }
        else if (gameMode == GameMode::Local) {
            drawLocalGame(
                phase,
                currentTurn,
                playerBoard,
                enemyBoard,
                btnRandomLeft,
                btnReadyLeft,
                btnRandomRight,
                btnReadyRight,
                btnStart,
                btnPlayAgain,
                btnBackMenu,
                statusPanelLeft,
                statusPanelRight,
                window
            );
        }
        else if (gameMode == GameMode::NetworkGame) {
            drawNetworkGame(
                phase,
                player1Ready,
                playerBoard,
                enemyBoard,
                btnRandomLeft,
                btnReadyLeft,
                btnStart,
                btnPlayAgain,
                btnBackMenu,
                statusPanelLeft,
                statusPanelRight,
                networkSetup,
                window
            );
        }

        window.display();
    }

    return 0;
}
