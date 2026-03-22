#include "SceneGame.hpp"
#include "SceneManager.hpp"
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>
#include <switch.h>
#include <cstdio>

SceneGame::SceneGame(SceneManager& manager, SDL_Renderer* ren, TTF_Font* f)
    : Scene(manager, ren), font(f) {
    buttonSound = Mix_LoadWAV("audio/pop1.wav");
    currentText = "Welcome to the game!";
}

void SceneGame::performAction() {
    if (buttonSound) Mix_PlayChannel(-1, buttonSound, 0);
    printf("Action performed!\n");
}

void SceneGame::moveUp() {
    printf("Move Up\n");
}

void SceneGame::moveDown() {
    printf("Move Down\n");
}

void SceneGame::handleInput(u64 kDown) {
    if (kDown & HidNpadButton_B) sceneManager.switchTo("menu");
    if (kDown & HidNpadButton_A) performAction();
    if (kDown & HidNpadButton_Up) moveUp();
    if (kDown & HidNpadButton_Down) moveDown();
}

void SceneGame::update(float deltaTime) {
    // Optional: animation updates
}

void SceneGame::render(SDL_Renderer* renderer) {
    if (!font) return;

    SDL_SetRenderDrawColor(renderer, 0, 50, 0, 255);
    SDL_RenderClear(renderer);

    SDL_Color color = {255, 255, 255, 255};
    SDL_Surface* surf = TTF_RenderText_Solid(font, currentText.c_str(), color);
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_Rect dst = {100, 100, surf->w, surf->h};
    SDL_FreeSurface(surf);
    SDL_RenderCopy(renderer, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
}
