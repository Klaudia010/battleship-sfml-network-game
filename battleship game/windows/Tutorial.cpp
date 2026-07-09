#include "Tutorial.h"
#include <iostream>

Tutorial::Tutorial(const sf::Vector2f& windowSize)
    : btnNext(windowSize.x - 150.f, windowSize.y - 80.f, 120.f, 40.f, "Next"),
      btnBack(50.f, windowSize.y - 80.f, 120.f, 40.f, "Back"),
      btnExit(windowSize.x / 2 - 60.f, windowSize.y - 80.f, 120.f, 40.f, "Menu"),
      descriptionText(font)
{
    if (!font.openFromFile("C:/Users/Klaud/Desktop/Sem 6/CaDP/project/Consolas-Regular.ttf")) {
        std::cerr << "Could not load font for tutorial." << std::endl;
    }

    descriptionText.setFont(font);
    descriptionText.setCharacterSize(22);
    descriptionText.setFillColor(sf::Color::White);
    descriptionText.setPosition({50.f, 50.f});

    // Start loading frames in a background thread
    std::thread loader(&Tutorial::loadFramesAsync, this);
    loader.detach(); // Let it run independently

    updateStepContent();
}

void Tutorial::loadFramesAsync() {
    for (int i = 0; i <= photoSteps; ++i) {
        sf::Texture tex;
        std::string filename = "tutorial_step_" + std::to_string(i) + ".png";
        
        if (tex.loadFromFile(filename)) {
            stepTextures.push_back(std::move(tex));
        } else {
            stepTextures.push_back(sf::Texture()); 
        }
    }
    framesLoaded = true;
}

// Update the description text and any other content based on the current step
void Tutorial::updateStepContent() {
    switch (currentStep) {
        case 0:
            descriptionText.setString("Welcome to Battleship!\n\nUse the grid to position your fleet.\nClick 'Next' to see how.");

            break;
        case 1:
            descriptionText.setString("STEP 1: PLACEMENT\n\n"
                                    "Use 'Randomize' to quickly place your ships.\n\n"
                                    "For custom placement:\n\nRight-click a ship to pick it up,\nleft-click to rotate it.\n"
                                    "Your opponent cannot see your ships!");
            break;
        case 2:
            descriptionText.setString("STEP 2: BATTLE\n\n"
                                    "Click the enemy grid to fire.\n"
                                    "\t-> Red = Ship sunk\n\t-> Orange = Hit a part\n\t-> White = Miss.");
            break;
    }
}

void Tutorial::update(sf::RenderWindow& window) {
    if (!framesLoaded || stepTextures.empty()) return;

    // Determine which photo index to use based on the step
    int textureIndex = 0;

    if (currentStep == 1) {
        if (animationClock.getElapsedTime().asMilliseconds() > 1000) {
            currentFrame = (currentFrame + 1) % 4; // Loop between 0 and 3
            animationClock.restart();
        }
        textureIndex = currentFrame;
    } 
    else if (currentStep == 2) {
        textureIndex = 4; 
    }

    // Apply the texture to the sprite
    if (!tutorialSprite.has_value()) {
        tutorialSprite.emplace(stepTextures[textureIndex]);
    } else {
        tutorialSprite->setTexture(stepTextures[textureIndex]);
    }

    const float targetWidth = 450.f; 
    const float targetHeight = 460.f;

    // Get current texture size
    sf::Vector2u texSize = tutorialSprite->getTexture().getSize();
    
    // Calculate scale factor (target / original)
    float factorX = targetWidth / static_cast<float>(texSize.x);
    float factorY = targetHeight / static_cast<float>(texSize.y);

    tutorialSprite->setScale({factorX, factorY});
    
    tutorialSprite->setPosition({550.f, 20.f});
}

// Returns the phase the game should switch to, or 'Menu' if nothing clicked
GameMode Tutorial::handleEvents(sf::RenderWindow& window, const sf::Event& event) {
    if (btnNext.isClicked(window, event)) {
        if (currentStep < maxSteps) {
            currentStep++;
            currentFrame = 0;
            animationClock.restart();
            updateStepContent();
        }
    }
    
    if (btnBack.isClicked(window, event)) {
        if (currentStep > 0) {
            currentStep--;
            currentFrame = 0;
            animationClock.restart();
            updateStepContent();
        } else {
            return GameMode::Menu;
        }
    }

    if (btnExit.isClicked(window, event)) {
        currentStep = 0; 
        currentFrame = 0;
        updateStepContent();
        return GameMode::Menu;
    }
    
    return GameMode::HowToPlay;
}

void Tutorial::draw(sf::RenderWindow& window) {
    window.draw(descriptionText);
    
    if (currentStep > 0) {
        if (framesLoaded && !stepTextures.empty()) {
            window.draw(*tutorialSprite);
        } else {
            sf::Text loading(font, "Loading Instruction...", 25);
            loading.setFillColor(sf::Color::White);
            loading.setPosition(sf::Vector2f{500.f, 300.f}); 
            window.draw(loading);
        }
    }

    if (currentStep < maxSteps) {
        btnNext.draw(window);
    }

    btnBack.draw(window);
    btnExit.draw(window);
}