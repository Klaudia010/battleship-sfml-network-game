#include "Board.h"
#include <random>
#include <iostream>


//VISUAL CONSTANTS
const sf::Color BOARD_COLOUR = sf::Color::White;


Board::Board(float x, float y) : startX(x), startY(y) {
    for (int i = 0; i < 10; ++i) {
        for (int j = 0; j < 10; ++j) {
            grid[i][j] = 0;
            cells[i][j].setSize({cellSize, cellSize});
            cells[i][j].setFillColor(sf::Color::Transparent);
            cells[i][j].setOutlineColor(BOARD_COLOUR);
            cells[i][j].setOutlineThickness(1.f);
            cells[i][j].setPosition({x + i * cellSize, y + j * cellSize});
        }
    }
    initLabels();
    clearBattleMarks();
}

bool Board::canPlaceShip(int row, int col, int length, bool horizontal) {
    for (int i = 0; i < length; ++i) {
        int r = row + (horizontal ? 0 : i);
        int c = col + (horizontal ? i : 0);

        if (r < 0 || r >= 10 || c < 0 || c >= 10 || grid[r][c] != 0) {
            return false;
        }

        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                int nr = r + dr;
                int nc = c + dc;
                if (nr >= 0 && nr < 10 && nc >= 0 && nc < 10 && grid[nr][nc] == 1) return false;
            }
        }
    }
    return true;
}

void Board::placeShipsRandomly() {
    ships.clear();
    for(int i=0; i<10; ++i) for(int j=0; j<10; ++j) grid[i][j] = 0;

    std::vector<int> shipLengths = {2, 1};
    std::random_device rd;
    std::mt19937 gen(rd());

    for (int length : shipLengths) {
        bool placed = false;
        while (!placed) {
            int row = std::uniform_int_distribution<>(0, 9)(gen);
            int col = std::uniform_int_distribution<>(0, 9)(gen);
            bool horizontal = std::uniform_int_distribution<>(0, 1)(gen);

            if (canPlaceShip(row, col, length, horizontal)) {
                for (int i = 0; i < length; ++i) {
                    grid[row + (horizontal ? 0 : i)][col + (horizontal ? i : 0)] = 1;
                }
                Ship newShip(length, horizontal, sf::Color::Blue);
                newShip.setPosition(startX + col * cellSize, startY + row * cellSize);
                ships.push_back(newShip);
                placed = true;
            }
        }
    }
}

void Board::clearShipFromGrid(const Ship& ship) {
    sf::Vector2f pos = ship.getPosition();
    int col = std::round((pos.x - startX) / cellSize);
    int row = std::round((pos.y - startY) / cellSize);

    for (int i = 0; i < ship.getLength(); ++i) {
        int r = row + (ship.isHorizontal() ? 0 : i);
        int c = col + (ship.isHorizontal() ? i : 0);
        if (r >= 0 && r < 10 && c >= 0 && c < 10) grid[r][c] = 0;
    }
}

void Board::handleEvents(const sf::Event& event, sf::RenderWindow& window) {
    if (!setupInteractionEnabled) {
            return;
    }
    for (auto& ship : ships) {
        if (const auto* mouseBtn = event.getIf<sf::Event::MouseButtonPressed>()) {
            //LEFT CLICK: Pick up or Drop
            if (mouseBtn->button == sf::Mouse::Button::Left && ship.isMouseOver(window)) {
                if (!ship.isBeingMoved() && placingShips == false) {
                    clearShipFromGrid(ship);
                    sf::Vector2i mousePos = sf::Mouse::getPosition(window);
                    sf::Vector2f worldPos = window.mapPixelToCoords(mousePos);

                    ship.setDragOffset(worldPos - ship.getPosition());
                    ship.setBeingMoved(true);
                    setPlacingShips(true);
                } 
                else {
                    sf::Vector2f pos = ship.getPosition();
                    int col = std::round((pos.x - startX) / cellSize);
                    int row = std::round((pos.y - startY) / cellSize);

                    if (canPlaceShip(row, col, ship.getLength(), ship.isHorizontal())) {
                        ship.setBeingMoved(false);
                        ship.setPosition(startX + col * cellSize, startY + row * cellSize);
                        for (int i = 0; i < ship.getLength(); ++i) {
                            int r = row + (ship.isHorizontal() ? 0 : i);
                            int c = col + (ship.isHorizontal() ? i : 0);
                            grid[r][c] = 1;
                        }
                        setPlacingShips(false);
                    }
                }
            }
            
            // RIGHT CLICK: Rotate while moving
            if (mouseBtn->button == sf::Mouse::Button::Right && ship.isBeingMoved()) {
                sf::Vector2i mousePos = sf::Mouse::getPosition(window);
                sf::Vector2f worldPos = window.mapPixelToCoords(mousePos);

                ship.rotate();

                // Recalculate offset AFTER rotation
                ship.setDragOffset(worldPos - ship.getPosition());

                // immediately reposition ship
                ship.setPosition(worldPos.x - ship.getDragOffset().x,
                                worldPos.y - ship.getDragOffset().y);
            }
        }
    }
}

// Highlight a cell with a semi-transparent color (used for hover and placement preview)
void Board::update(sf::RenderWindow& window) {

    for (int i = 0; i < 10; ++i) {
        for (int j = 0; j < 10; ++j) {
            cells[i][j].setFillColor(sf::Color::Transparent);
        }
    }

    if (!setupInteractionEnabled) {
        return;
    }

    for (auto& ship : ships) {
        ship.update(window);

        if (ship.isBeingMoved()) {
            sf::Vector2f pos = ship.getPosition();

            int col = std::round((pos.x - startX) / cellSize);
            int row = std::round((pos.y - startY) / cellSize);

            bool valid = canPlaceShip(row, col, ship.getLength(), ship.isHorizontal());
            ship.setValidPosition(valid);

            //Highlight cells where ship would be placed
            for (int i = 0; i < ship.getLength(); ++i) {
                int r = row + (ship.isHorizontal() ? 0 : i);
                int c = col + (ship.isHorizontal() ? i : 0);

                if (r >= 0 && r < 10 && c >= 0 && c < 10) {
                    sf::Color color = valid ? sf::Color::Green : sf::Color::Red;
                    color.a = 150; // transparent overlay
                    cells[c][r].setFillColor(color);
                }
            }
        }
    }
}

void Board::initLabels() {

    if (!font.openFromFile("C:/Users/Klaud/Desktop/Sem 6/CaDP/project/Consolas-Regular.ttf")) {
        std::cerr << "Could not load font! Labels will not show for the board." << std::endl;
        return;
    }

    labels.clear();
    for (int i = 0; i < 10; ++i) {
        // Rows A-J
        sf::Text row(font);
        row.setString(std::string(1, 'A' + i));
        row.setCharacterSize(18);
        row.setFillColor(BOARD_COLOUR);
        row.setPosition({startX - 25.f, startY + i * cellSize + 10.f});
        labels.push_back(row);

        // Cols 1-10
        sf::Text col(font);
        col.setString(std::to_string(i + 1));
        col.setCharacterSize(18);
        col.setFillColor(sf::Color::White);
        col.setPosition({startX + i * cellSize + 12.f, startY - 30.f});
        labels.push_back(col);
    }
}

void Board::draw(sf::RenderWindow& window) {
    for (auto& label : labels) {
        window.draw(label);
    }

    for (int i = 0; i < 10; ++i) {
        for (int j = 0; j < 10; ++j) {
            window.draw(cells[i][j]);
        }
    }

    if (shipsVisible) {
        for (auto& ship : ships) {
            ship.setHoverEnabled(setupInteractionEnabled);
            ship.draw(window);
        }
    }

    drawBattleMarks(window);

    bool hoveredHasBattleMark =
        hoveredRow != -1 &&
        hoveredCol != -1 &&
        battleMarks[hoveredRow][hoveredCol] != BattleMark::None;

    if (hoveredRow != -1 && hoveredCol != -1 && !hoveredHasBattleMark) {
        sf::Color hoverColor = sf::Color(220, 220, 220, 90);
        drawCellHighlight(window, hoveredRow, hoveredCol, hoverColor);
    }
}

/* Copy the board grid into FleetLayout - each visible ship is converted into a simple data record */
FleetLayout Board::exportFleetLayout() const {
    FleetLayout layout;
    layout.clear();

    for (int r = 0; r < 10; ++r) {
        for (int c = 0; c < 10; ++c) {
            layout.grid[r][c] = grid[r][c];
        }
    }

    for (const auto& ship : ships) {
        sf::Vector2f pos = ship.getPosition();

        int col = std::round((pos.x - startX) / cellSize);
        int row = std::round((pos.y - startY) / cellSize);

        ShipPlacement placement;
        placement.start = { row, col };
        placement.length = ship.getLength();
        placement.horizontal = ship.isHorizontal();

        layout.ships.push_back(placement);
    }

    return layout;
}

BoardViewSnapshot Board::exportViewSnapshot() const {
    BoardViewSnapshot snapshot;
    snapshot.fleet = exportFleetLayout();
    snapshot.shipsVisible = shipsVisible;

    for (int row = 0; row < 10; ++row) {
        for (int col = 0; col < 10; ++col) {
            switch (battleMarks[row][col]) {
                case BattleMark::Miss:
                    snapshot.marks[row][col] = BoardMarkSnapshot::Miss;
                    break;
                case BattleMark::Hit:
                    snapshot.marks[row][col] = BoardMarkSnapshot::Hit;
                    break;
                case BattleMark::Sunk:
                    snapshot.marks[row][col] = BoardMarkSnapshot::Sunk;
                    break;
                case BattleMark::None:
                default:
                    snapshot.marks[row][col] = BoardMarkSnapshot::None;
                    break;
            }
        }
    }

    return snapshot;
}

void Board::importViewSnapshot(const BoardViewSnapshot& snapshot) {
    importFleetLayout(snapshot.fleet);
    clearBattleMarks();

    for (int row = 0; row < 10; ++row) {
        for (int col = 0; col < 10; ++col) {
            switch (snapshot.marks[row][col]) {
                case BoardMarkSnapshot::Miss:
                    battleMarks[row][col] = BattleMark::Miss;
                    break;
                case BoardMarkSnapshot::Hit:
                    battleMarks[row][col] = BattleMark::Hit;
                    break;
                case BoardMarkSnapshot::Sunk:
                    battleMarks[row][col] = BattleMark::Sunk;
                    break;
                case BoardMarkSnapshot::None:
                default:
                    battleMarks[row][col] = BattleMark::None;
                    break;
            }
        }
    }

    setShipsVisible(snapshot.shipsVisible);
    clearHover();
    clearSelectedCell();
}

/* Get the cell coordinates from mouse position */
bool Board::getCellFromMouse(sf::RenderWindow& window, int& row, int& col) const {
    sf::Vector2i mousePos = sf::Mouse::getPosition(window);
    sf::Vector2f worldPos = window.mapPixelToCoords(mousePos);

    float boardWidth = 10 * cellSize;
    float boardHeight = 10 * cellSize;

    if (worldPos.x < startX || worldPos.x >= startX + boardWidth ||
        worldPos.y < startY || worldPos.y >= startY + boardHeight) {
        return false;
    }

    col = static_cast<int>((worldPos.x - startX) / cellSize);
    row = static_cast<int>((worldPos.y - startY) / cellSize);

    return true;
}

void Board::updateHover(sf::RenderWindow& window) {
    int row = -1;
    int col = -1;

    if (getCellFromMouse(window, row, col)) {
        hoveredRow = row;
        hoveredCol = col;
    } else {
        hoveredRow = -1;
        hoveredCol = -1;
    }
}

void Board::clearHover() {
    hoveredRow = -1;
    hoveredCol = -1;
}

void Board::setSelectedCell(int row, int col) {
    selectedRow = row;
    selectedCol = col;
}

void Board::clearSelectedCell() {
    selectedRow = -1;
    selectedCol = -1;
}

void Board::drawCellHighlight(sf::RenderWindow& window, int row, int col, sf::Color color) const {
    if (row < 0 || row >= 10 || col < 0 || col >= 10) {
        return;
    }

    sf::RectangleShape overlay;
    overlay.setSize({cellSize - 2.f, cellSize - 2.f});
    overlay.setPosition({startX + col * cellSize + 1.f, startY + row * cellSize + 1.f});
    overlay.setFillColor(color);
    overlay.setOutlineThickness(1.5f);
    overlay.setOutlineColor(sf::Color::White);

    window.draw(overlay);
}

void Board::clearBattleMarks() {
    for (auto& row : battleMarks) {
        row.fill(BattleMark::None);
    }
}

void Board::setBattleMark(int row, int col, ShotResult result) {
    if (row < 0 || row >= 10 || col < 0 || col >= 10) {
        return;
    }

    switch (result) {
        case ShotResult::Miss:
            battleMarks[row][col] = BattleMark::Miss;
            break;
        case ShotResult::Hit:
            battleMarks[row][col] = BattleMark::Hit;
            break;
        case ShotResult::Sunk:
            battleMarks[row][col] = BattleMark::Sunk;
            break;
        default:
            break;
    }
}

void Board::drawBattleMarks(sf::RenderWindow& window) const {
    for (int row = 0; row < 10; ++row) {
        for (int col = 0; col < 10; ++col) {
            sf::Color color;
            bool shouldDraw = true;

            switch (battleMarks[row][col]) {
                case BattleMark::Miss:
                    color = sf::Color(100, 130, 170, 250);
                    break;
                case BattleMark::Hit:
                    color = sf::Color(255, 140, 0, 250);
                    break;
                case BattleMark::Sunk:
                    color = sf::Color(220, 40, 40, 250);
                    break;
                case BattleMark::None:
                default:
                    shouldDraw = false;
                    break;
            }

            if (shouldDraw) {
                drawCellHighlight(window, row, col, color);
            }
        }
    }
}

void Board::importFleetLayout(const FleetLayout& layout) {
    ships.clear();

    for (int row = 0; row < 10; ++row) {
        for (int col = 0; col < 10; ++col) {
            grid[row][col] = layout.grid[row][col];
        }
    }

    for (const auto& placement : layout.ships) {
        Ship ship(placement.length, placement.horizontal, sf::Color::Blue);

        float x = startX + placement.start.col * cellSize;
        float y = startY + placement.start.row * cellSize;

        ship.setPosition(x, y);
        ship.setBeingMoved(false);
        ship.setValidPosition(true);

        ships.push_back(ship);
    }

    setPlacingShips(false);
}

void Board::setShipsVisible(bool visible) {
    shipsVisible = visible;
}

bool Board::hasBattleMark(int row, int col) const {
    if (row < 0 || row >= 10 || col < 0 || col >= 10) {
        return false;
    }

    return battleMarks[row][col] != BattleMark::None;
}
