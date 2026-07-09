#pragma once
#include <vector>
#include <SFML/Graphics.hpp>
#include "Ship.h"
#include "common/FleetLayout.h"
#include "common/ShotResult.h"
#include "common/BoardViewSnapshot.h"

// Board class to represent the player's and enemy's boards, handle ship placement, and display battle marks.
class Board{
    private:
        sf::RectangleShape cells[10][10];
        int grid[10][10]; // 0 - empty, 1 - ship
        const float cellSize = 40.f;
        float startX, startY;

        std::vector<Ship> ships;
        sf::Font font;
        std::vector<sf::Text> labels; // 10 for rows, 10 for columns
        bool placingShips = false;
        bool setupInteractionEnabled = true;

        void initLabels();

        int hoveredRow = -1;
        int hoveredCol = -1;

        int selectedRow = -1;
        int selectedCol = -1;

        void drawCellHighlight(sf::RenderWindow& window, int row, int col, sf::Color color) const;

        enum class BattleMark {
            None,
            Miss,
            Hit,
            Sunk
        };

        std::array<std::array<BattleMark, 10>, 10> battleMarks{};


        bool shipsVisible = true;
        
    public:
        Board(float width, float height);
        void draw(sf::RenderWindow& window);
        void placeShipsRandomly();
        void clearShipFromGrid(const Ship &ship);
        bool canPlaceShip(int x, int y, int length, bool horizontal);
        void handleEvents(const sf::Event& event, sf::RenderWindow& window);
        void update(sf::RenderWindow &window);

        void setPlacingShips(bool placing) { placingShips = placing; }
        void setSetupInteractionEnabled(bool enabled) { setupInteractionEnabled = enabled; }

        /* Board can produce a simple version of its ships (row, col, length, direction) */
        FleetLayout exportFleetLayout() const;
        BoardViewSnapshot exportViewSnapshot() const;
        void importViewSnapshot(const BoardViewSnapshot& snapshot);
        
        /* Get the cell coordinates from mouse position */
        bool getCellFromMouse(sf::RenderWindow& window, int& row, int& col) const;
        void updateHover(sf::RenderWindow& window);
        void clearHover();

        void setSelectedCell(int row, int col);
        void clearSelectedCell();

        // Permanent memory of hits and misses for battle phase
        void setBattleMark(int row, int col, ShotResult result);
        void clearBattleMarks();

        void importFleetLayout(const FleetLayout& layout);

        void setShipsVisible(bool visible);

        bool hasBattleMark(int row, int col) const;

        void drawBattleMarks(sf::RenderWindow& window) const;
}; 
