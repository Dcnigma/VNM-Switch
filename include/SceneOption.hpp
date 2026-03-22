#pragma once
#include <switch.h> // u64, HidNpadButton_*
#include "Scene.hpp"
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>
#include <string>
#include <vector>

class SceneOption : public Scene {
public:
    SceneOption(SceneManager& manager, SDL_Renderer* renderer, TTF_Font* font);
    ~SceneOption();

    void handleInput(u64 kDown) override;
    void update(float deltaTime) override;
    void render(SDL_Renderer* renderer) override;

private:
    // --- Core ---
    TTF_Font* font;
    SDL_Renderer* renderer;
    Mix_Chunk* buttonSound;
    SDL_Texture* bgTexture;
    std::vector<std::string> menuItems;
    int selectedIndex;

    // --- Delete save modal ---
    bool showingConfirm;
    int confirmIndex; // 0 = Yes, 1 = No
    SDL_Texture* deleteBgTexture;
    void startDeleteConfirm();
    void cancelDeleteConfirm();
    void performDelete();

    // --- Delete save fade ---
    bool fadingModalIn;   // fade-in flag
    bool fadingModalOut;  // fade-out flag
    float modalAlpha;     // modal opacity

    // --- "Save deleted!" message ---
    bool showDeletedMsg;
    float deletedMsgTimer; // duration
    float deletedMsgAlpha; // opacity
    SDL_Texture* deletedMsgTexture;

    // --- Credits screen ---
    bool showingCredits;
    float creditsScrollY;
    std::vector<std::string> creditsText;
    std::vector<SDL_Texture*> creditsTextures;
    SDL_Texture* creditsBgTexture;
    Mix_Music* creditsMusic;
    void startCredits();
    void closeCredits();
    void renderCredits(SDL_Renderer* renderer);

    // --- Credits fade ---
    float creditsAlpha;      // visual opacity
    float creditsVolume;     // audio volume
    bool fadingCreditsIn;
    bool fadingCreditsOut;

    // --- Helpers ---
    void moveUp();
    void moveDown();
    void performAction();
    void loadBackground(const std::string& path);
};
