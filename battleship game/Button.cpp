#include "Button.h"
#include <iostream>

Button::Button(float x, float y, float w, float h, std::string text) : label(font) {

    if (!font.openFromFile("C:/Users/Klaud/Desktop/Sem 6/CaDP/project/Consolas-Regular.ttf")) {
        std::cerr << "Failed to load font for Button!" << std::endl;
    }
    
    shape.setPosition({x, y});
    shape.setSize({w, h});
    shape.setFillColor(idleColor);
    shape.setOutlineThickness(2.f);
    shape.setOutlineColor(sf::Color::White);

    label.setString(text);
    label.setCharacterSize(20);
    label.setFillColor(sf::Color::White);
    
    // Center the text in the button
    sf::FloatRect textBounds = label.getLocalBounds();
    label.setOrigin({
        textBounds.position.x + textBounds.size.x / 2.f,
        textBounds.position.y + textBounds.size.y / 2.f
    });
    label.setPosition({x + w / 2.f, y + h / 2.f});
}

void Button::draw(sf::RenderWindow& window) {
    if (isMouseOver(window)) shape.setFillColor(hoverColor);
    else shape.setFillColor(idleColor);
    
    window.draw(shape);
    window.draw(label);
}

bool Button::isMouseOver(sf::RenderWindow& window) {
    sf::Vector2i mousePos = sf::Mouse::getPosition(window);
    sf::Vector2f worldPos = window.mapPixelToCoords(mousePos);
    return shape.getGlobalBounds().contains(static_cast<sf::Vector2f>(worldPos));
}

bool Button::isClicked(sf::RenderWindow& window, sf::Event event) {
    if (const auto* mouseBtn = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mouseBtn->button == sf::Mouse::Button::Left && isMouseOver(window)) {
            return true;
        }
    }
    return false;
}

void Button::setText(const std::string& text) {
    label.setString(text);
    
    // Re-center the text after changing it
    sf::FloatRect textBounds = label.getLocalBounds();
    label.setOrigin({
        textBounds.position.x + textBounds.size.x / 2.f,
        textBounds.position.y + textBounds.size.y / 2.f
    });
    label.setPosition({
        shape.getPosition().x + shape.getSize().x / 2.f,
        shape.getPosition().y + shape.getSize().y / 2.f
    });
}
