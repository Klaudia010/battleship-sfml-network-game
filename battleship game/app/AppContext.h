#pragma once

#include "../Board.h"
#include "../Button.h"
#include "../core/GameBoard.h"
#include "../common/GamePhase.h"
#include "../common/GameMode.h"
#include "../common/BattleTurn.h"
#include "../common/FleetLayout.h"
#include "../windows/Menu.h"
#include "../windows/Tutorial.h"
#include "../network/NetworkSetup.h"
#include "StatusPanel.h"

// AppContext aggregates the core state, game logic, and UI objects
// used throughout the application.

// Tracks the current application state during game execution.
struct AppState {
    GamePhase phase = GamePhase::Player1Setup; 
    GameMode gameMode = GameMode::Menu;       
    BattleTurn currentTurn = BattleTurn::Player1; 

    FleetLayout player1Layout;
    FleetLayout player2Layout;

    bool player1Ready = false; 
    bool player2Ready = false; 

    bool networkStartRequested = false;
    bool networkPlayAgainRequested = false; 
};

/// Holds the core game boards used by the game logic.
struct AppLogic {
    GameBoard playerLogicBoard; 
    GameBoard enemyLogicBoard;  
};

/// Contains UI elements and layout objects used for rendering and input.
struct AppUI {
    Button btnRandomLeft{50.f, 520.f, 195.f, 40.f, "Randomize"}; 
    Button btnReadyLeft{255.f, 520.f, 195.f, 40.f, "Ready"};    

    Button btnRandomRight{550.f, 520.f, 195.f, 40.f, "Randomize"};  
    Button btnReadyRight{755.f, 520.f, 195.f, 40.f, "Ready"};     

    Button btnStart{410.f, 520.f, 180.f, 40.f, "Start Game"}; 
    Button btnPlayAgain{410.f, 520.f, 180.f, 40.f, "Play Again"};
    Button btnBackMenu{30.f, 20.f, 110.f, 32.f, "<- Menu"}; 

    Board playerBoard{50.f, 100.f}; // Player board UI position
    Board enemyBoard{550.f, 100.f}; // Enemy board UI position

    StatusPanel statusPanelLeft{50.f, 515.f, 300.f, 75.f}; // Status display for the left player
    StatusPanel statusPanelRight{650.f, 515.f, 300.f, 75.f}; // Status display for the right player

    Menu mainMenu{{1000.f, 600.f}};
    Tutorial tutorial{{1000.f, 600.f}};
    NetworkSetup networkSetup{{1000.f, 600.f}};
};

/// Root container for the entire application runtime context.
struct AppContext {
    AppState state; 
    AppLogic logic; 
    AppUI ui;      
};