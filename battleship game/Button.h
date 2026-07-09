#pragma once
#include <SFML/Graphics.hpp>
#include <string>

class Button {
public:
    Button(float x, float y, float w, float h, std::string text);
    void draw(sf::RenderWindow& window);
    bool isMouseOver(sf::RenderWindow& window);
    bool isClicked(sf::RenderWindow& window, sf::Event event);
    void setText(const std::string& text);

private:
    sf::Font font;
    sf::RectangleShape shape;
    sf::Text label;
    sf::Color idleColor = sf::Color(70, 70, 70);
    sf::Color hoverColor = sf::Color(100, 100, 100);
};