#pragma once
#include <SFML/Graphics.hpp>

// Ship class to represent a ship on the board, handle its rendering, and manage user interactions for placement and rotation.
class Ship {
private:
    int length;
    bool horizontal;
    sf::RectangleShape body;
    const float cellSize = 40.f;

    bool isClicked = false; 
    sf::Color baseColor;
    bool beingMoved = false; 
    bool validPosition = true;
    sf::Vector2f dragOffset;

    bool hoverEnabled = true;
    
public:
    Ship(int length, bool horizontal, sf::Color color);
    void draw(sf::RenderWindow& window);
    void setPosition(float x, float y);
    void handleEvent(const sf::Event& event, sf::RenderWindow& window);
    bool isMouseOver(sf::RenderWindow& window);

    //for user placement movement and rotation
    void update(sf::RenderWindow& window);
    void rotate(); //swap horizontal/vertical
    bool isMoving() const { return beingMoved; }

    //getters and setters
    int getLength() const { return length; }
    bool isHorizontal() const { return horizontal; }
    bool isBeingMoved() const { return beingMoved; }
    sf::Vector2f getDragOffset() const { return dragOffset; }
    sf::Vector2f getPosition() const { return body.getPosition(); }
    

    void setBeingMoved(bool moving) { beingMoved = moving; }
    void setHorizontal(bool h);
    void setColor(sf::Color color) { baseColor = color; }
    void setValidPosition(bool valid) { validPosition = valid; }
    void setDragOffset(const sf::Vector2f& offset) { dragOffset = offset; }

    void setHoverEnabled(bool enabled) { hoverEnabled = enabled; }
};
