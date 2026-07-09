#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include "AppContext.h"

/// Initialize the application context and reset the game state.
void initializeApp(AppContext& app);

/// Update the visible status panels based on the current game mode and phase.
void updateStatus(
    AppContext& app,
    const std::string& title,
    const std::string& message,
    const std::string& detail = ""
);

/// Determine whether the local player currently has the turn in a network game.
bool isMyTurn(const AppContext& app);

/// Reset the network game view and clear any temporary battle markers.
void resetNetworkView(AppContext& app);

/// Update the window title to reflect current network game status.
void updateNetworkTitle(const AppContext& app, sf::RenderWindow& window);