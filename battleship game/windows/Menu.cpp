#include "Menu.h"
#include "../Button.h"
#include <iostream>

namespace {
    void centerDescriptionText(sf::Text& text, float x, float y) {
        auto bounds = text.getLocalBounds();
        text.setOrigin({
            bounds.position.x + bounds.size.x / 2.f,
            bounds.position.y + bounds.size.y / 2.f
        });
        text.setPosition({x, y});
    }
}

Menu::Menu(const sf::Vector2f& windowSize)
    : btnLocal(50.f, 100.f, 200.f, 50.f, "Local Game"),
      btnNetwork(50.f, 200.f, 200.f, 50.f, "Network Game"),
      btnHowToPlay(50.f, 300.f, 200.f, 50.f, "How To Play"),
      btnResumeLocal(350.f, 220.f, 300.f, 50.f, "Resume Local Game"),
      descriptionText(font)
{

    if (!font.openFromFile("C:/Users/Klaud/Desktop/Sem 6/CaDP/project/Consolas-Regular.ttf")) {
        std::cerr << "Could not load font for Menu." << std::endl;
    }

    descriptionText.setFont(font);
    descriptionText.setCharacterSize(18);
    descriptionText.setFillColor(sf::Color::Cyan);
    
    descriptionText.setString("");
    centerDescriptionText(descriptionText, windowSize.x / 2.f, windowSize.y - 100.f);

}

GameMode Menu::handleEvents(sf::RenderWindow& window, const sf::Event& event) {
    if (btnLocal.isClicked(window, event)) {
        resumeRequested = false;
        return GameMode::Local;
    }
    if (resumeAvailable && btnResumeLocal.isClicked(window, event)) {
        resumeRequested = true;
        return GameMode::Local;
    }
    if (btnNetwork.isClicked(window, event)) {
        return GameMode::Network; 
    }
    if (btnHowToPlay.isClicked(window, event)) {
        return GameMode::HowToPlay;
    }
    return GameMode::Menu; 
}


void Menu::update(sf::RenderWindow &window)
{
    descriptionText.setString("");

    float targetX = 1000.f / 2.f;
    float targetY = 600.f - 100.f;

    if (btnLocal.isMouseOver(window)) {
        descriptionText.setString("Play with a friend on this laptop (Hotseat).");
        centerDescriptionText(descriptionText, targetX, targetY);
    } 
    else if (btnNetwork.isMouseOver(window)) {
        descriptionText.setString("Connect via VPN to play with a friend remotely.");
        centerDescriptionText(descriptionText, targetX, targetY);
    } 
    else if (btnHowToPlay.isMouseOver(window)) {
        descriptionText.setString("Learn the rules of Battleship.");
        centerDescriptionText(descriptionText, targetX, targetY);
    }
}

void Menu::draw(sf::RenderWindow &window)
{
    btnLocal.draw(window);
    btnNetwork.draw(window);
    btnHowToPlay.draw(window);

    if (resumeAvailable) {
        btnResumeLocal.draw(window);
    }
    
    if (descriptionText.getString() != "") {
        window.draw(descriptionText);
    }
}

void Menu::setResumeAvailable(bool available) {
    resumeAvailable = available;
}

bool Menu::consumeResumeLocalRequested() {
    bool value = resumeRequested;
    resumeRequested = false;
    return value;
}
