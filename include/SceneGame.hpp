#pragma once
#include <switch.h> // for u64, HidNpadButton_A, etc.
#include "Scene.hpp"
#include <SDL_ttf.h>
#include <SDL_mixer.h>
#include <string>

class SceneGame : public Scene {
public:
    SceneGame(SceneManager& manager, SDL_Renderer* renderer, TTF_Font* font);

    void handleInput(u64 kDown) override;
    void update(float deltaTime) override;
    void render(SDL_Renderer* renderer) override;

private:
    void performAction();
    void moveUp();
    void moveDown();

    TTF_Font* font;
    Mix_Chunk* buttonSound;
    std::string currentText;
};
