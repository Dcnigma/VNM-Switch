#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>
#include <SDL_image.h>
#include <vector>
#include <string>
#include <unordered_map>
#include "Scene.hpp"
#include "SceneManager.hpp"

class SceneMenu : public Scene {
public:
    SceneMenu(SceneManager& manager, SDL_Renderer* renderer, TTF_Font* font);
    ~SceneMenu();

    void handleInput(u64 kDown) override;
    void update(float deltaTime) override;
    void render(SDL_Renderer* renderer) override;

    void moveUp();
    void moveDown();
    void select();

    void onEnter() override; // play menu music
    void onExit() override;  // fade out menu music

private:
    SceneManager& sceneManager;
    TTF_Font* font;
    SDL_Renderer* renderer; // needed for creating textures

    std::vector<std::string> menuItems;
    int selectedIndex;

    Mix_Music* bgMusic;
    std::string currentMusicFile; // track currently playing music

    // --- Members for background fading ---
    SDL_Texture* bgTexture;      // currently displayed background
    SDL_Texture* nextBgTexture;  // next background for fade
    float fadeAlpha;             // 0.0 -> current, 1.0 -> next
    bool fading;                 // true if a fade is in progress
    std::unordered_map<std::string, std::string> bgImages; // map menu items to bg image paths

    void loadBackgroundTextureImmediate(const std::string& menuItem);
    void startBackgroundFade(const std::string& menuItem);
};
