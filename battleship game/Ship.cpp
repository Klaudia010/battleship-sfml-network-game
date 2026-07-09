#include "Ship.h"
#include <SFML/Window/Cursor.hpp>


//VISUAL CONSTANTS
const sf::Color COLOUR = sf::Color::Blue;
const sf::Color HOVER_COLOUR = sf::Color::Cyan;


Ship::Ship(int length, bool horizontal, sf::Color color) 
    : length(length), horizontal(horizontal), baseColor(color) {
    if (horizontal) {
        body.setSize({length * cellSize, cellSize});
    } else {
        body.setSize({cellSize, length * cellSize});
    }

    body.setOutlineColor(sf::Color(255, 255, 255, 150));
    body.setOutlineThickness(2.f);

}


void Ship::draw(sf::RenderWindow& window) {
    sf::Color displayColor = baseColor;

    if (hoverEnabled && isMouseOver(window)) {
        if (auto sizeAll = sf::Cursor::createFromSystem(sf::Cursor::Type::SizeAll)) {
            window.setMouseCursor(*sizeAll);
        }
    }

    if (beingMoved) {
        displayColor = sf::Color::Transparent;
    }
    else if (hoverEnabled && isMouseOver(window)) {
        displayColor = HOVER_COLOUR;
        displayColor.a = 200;
    } else {
        displayColor.a = 150;
    }

    body.setFillColor(displayColor);
    window.draw(body);
}

bool Ship::isMouseOver(sf::RenderWindow& window) {
    sf::Vector2i mousePos = sf::Mouse::getPosition(window);
    sf::Vector2f worldPos = window.mapPixelToCoords(mousePos);
    return body.getGlobalBounds().contains(worldPos);
}

void Ship::setPosition(float x, float y) {
    body.setPosition({x, y});
}

void Ship::rotate() {
    //Get world position of the grab point BEFORE rotation
    sf::Vector2f grabWorldPos = body.getPosition() + dragOffset;

    sf::Vector2f oldSize = body.getSize();

    // Normalize offset (0–1 range)
    sf::Vector2f relative = {
        dragOffset.x / oldSize.x,
        dragOffset.y / oldSize.y
    };

    // Rotate ship (swap size)
    horizontal = !horizontal;
    body.setSize({oldSize.y, oldSize.x});

    sf::Vector2f newSize = body.getSize();

    // Rotate offset inside rectangle
    dragOffset = {
        relative.y * newSize.x,
        (1.f - relative.x) * newSize.y
    };

    // Reposition ship so grab point stays under cursor
    body.setPosition(grabWorldPos - dragOffset);
}

void Ship::update(sf::RenderWindow& window) {
    if (beingMoved) {
        sf::Vector2i mousePos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(mousePos);
        body.setPosition(worldPos - dragOffset);
    }
}
