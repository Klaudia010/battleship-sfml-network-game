#pragma once

#include <SFML/Graphics.hpp>
#include <iostream>
#include <string>

/*StatusPanel is a UI component that displays the current status of the game, such as the active player, game phase, and recent actions. It consists of a background rectangle and three text fields: title, message, and detail. The panel can be updated dynamically to reflect changes in the game state.*/

class StatusPanel {
public:
    StatusPanel(float x, float y, float w, float h)
        : title(font), message(font), detail(font) {

        background.setPosition({x, y});
        background.setSize({w, h});
        background.setFillColor(sf::Color(35, 35, 35, 235));
        background.setOutlineThickness(1.5f);
        background.setOutlineColor(sf::Color(220, 220, 220));

        if (!font.openFromFile("C:/Users/Klaud/Desktop/Sem 6/CaDP/project/Consolas-Regular.ttf")) {
            std::cerr << "Could not load font for StatusPanel." << std::endl;
        }

        title.setCharacterSize(22);
        title.setFillColor(sf::Color::White);
        title.setPosition({x + 12.f, y + 2.f});

        message.setCharacterSize(18);
        message.setFillColor(sf::Color::White);
        message.setPosition({x + 12.f, y + 28.f});

        detail.setCharacterSize(16);
        detail.setFillColor(sf::Color(200, 200, 200));
        detail.setPosition({x + 12.f, y + 50.f});
    }

    void setTitle(const std::string& text) {
        title.setString(text);
    }

    void setMessage(const std::string& text) {
        message.setString(text);
    }

    void setDetail(const std::string& text) {
        detail.setString(text);
    }

    void draw(sf::RenderWindow& window) {
        window.draw(background);
        window.draw(title);
        window.draw(message);
        window.draw(detail);
    }

private:
    sf::RectangleShape background;
    sf::Font font;
    sf::Text title;
    sf::Text message;
    sf::Text detail;
};