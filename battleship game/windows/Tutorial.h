#ifndef TUTORIAL_H
#define TUTORIAL_H

#include "../Button.h"
#include "../common/GameMode.h"
#include <vector>
#include <thread>
#include <atomic>

// Tutorial class to handle the tutorial interactions and rendering.
class Tutorial {
public: 
    Tutorial(const sf::Vector2f& windowSize);
    
    GameMode handleEvents(sf::RenderWindow& window, const sf::Event& event);
    
    void update(sf::RenderWindow& window);
    void draw(sf::RenderWindow& window);

private:
    Button btnNext;
    Button btnBack;
    Button btnExit;
    
    sf::Font font;
    sf::Text descriptionText;

    int currentStep = 0;
    int currentFrame = 0;
    int maxSteps = 2;
    int photoSteps = 4; 
    sf::Clock animationClock;
    
    std::vector<sf::Texture> stepTextures;
    std::optional<sf::Sprite> tutorialSprite;
    
    // Concurrency helpers
    std::atomic<bool> framesLoaded{false}; 
    void loadFramesAsync();
    void updateStepContent();
};

#endif