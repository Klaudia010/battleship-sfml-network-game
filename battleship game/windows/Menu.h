#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include "../Button.h"
#include "../common/GameMode.h"

// Menu class to handle the main menu interactions and rendering.
class Menu {
public:
    Menu(const sf::Vector2f& windowSize);
    
    GameMode handleEvents(sf::RenderWindow& window, const sf::Event& event);
    
    void update(sf::RenderWindow& window);
    void draw(sf::RenderWindow& window);

    void setResumeAvailable(bool available);
    bool consumeResumeLocalRequested();

private:
    Button btnLocal;
    Button btnNetwork;
    Button btnHowToPlay;
    Button btnResumeLocal;
    bool resumeAvailable = false;
    bool resumeRequested = false;
    
    sf::Font font;
    sf::Text descriptionText;
    std::string localDesc = "Play with a friend on one computer.";
    std::string networkDesc = "Host or Join a game over the network.";
};
