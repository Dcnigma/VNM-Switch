#include "SceneMenu.hpp"
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>
#include <SDL_image.h>
#include <iostream>

SceneMenu::SceneMenu(SceneManager& manager, SDL_Renderer* renderer, TTF_Font* f)
    : Scene(manager, renderer), sceneManager(manager), font(f),
      selectedIndex(0), bgMusic(nullptr), currentMusicFile(""),
      bgTexture(nullptr), nextBgTexture(nullptr), fadeAlpha(0.0f), fading(false), renderer(renderer)
{
    menuItems = {"Story", "Options", "Exit"};

    // Map menu items to their respective background image paths
    bgImages["Story"]   = "images/story_bg.png";
    bgImages["Options"] = "images/options_bg.png";
    bgImages["Exit"]    = "images/exit_bg.png";
}

void SceneMenu::update(float deltaTime) {
    // Smooth fade update
    if (fading) {
        fadeAlpha += deltaTime / 0.5f; // fade duration = 0.5s
        if (fadeAlpha >= 1.0f) {
            fadeAlpha = 1.0f;
            fading = false;
            if (bgTexture) SDL_DestroyTexture(bgTexture);
            bgTexture = nextBgTexture;
            nextBgTexture = nullptr;
        }
    }
}

// --- Music handling ---
void SceneMenu::onEnter() {
    if (!bgMusic) {
        bgMusic = Mix_LoadMUS("audio/menu.ogg");
        if (!bgMusic) std::cerr << "Failed to load menu music: " << Mix_GetError() << std::endl;
    }

    if (bgMusic) Mix_PlayMusic(bgMusic, -1);

    // Load initial background image immediately
    loadBackgroundTextureImmediate(menuItems[selectedIndex]);
}

void SceneMenu::onExit() {
    if (bgMusic) Mix_FadeOutMusic(500);
}

SceneMenu::~SceneMenu() {
    if (bgMusic) Mix_FreeMusic(bgMusic);
    if (bgTexture) SDL_DestroyTexture(bgTexture);
    if (nextBgTexture) SDL_DestroyTexture(nextBgTexture);
}

// --- Menu navigation ---
void SceneMenu::moveUp() {
    selectedIndex--;
    if (selectedIndex < 0) selectedIndex = menuItems.size() - 1;
    startBackgroundFade(menuItems[selectedIndex]);
}

void SceneMenu::moveDown() {
    selectedIndex++;
    if (selectedIndex >= (int)menuItems.size()) selectedIndex = 0;
    startBackgroundFade(menuItems[selectedIndex]);
}

void SceneMenu::select() {
    if (menuItems[selectedIndex] == "Story") {
        onExit();
        SDL_Delay(500);
        sceneManager.switchTo("story");
    } else if (menuItems[selectedIndex] == "Options") {
        onExit();
        sceneManager.switchTo("option");
    } else if (menuItems[selectedIndex] == "Exit") {
        sceneManager.requestExit();
    }
}

// --- Input handling ---
void SceneMenu::handleInput(u64 kDown) {
    if (kDown & HidNpadButton_Up) moveUp();
    if (kDown & HidNpadButton_Down) moveDown();
    if (kDown & HidNpadButton_A) select();
}

// --- Render menu ---
void SceneMenu::render(SDL_Renderer* renderer) {
    // Draw background with fade
    if (bgTexture && nextBgTexture && fading) {
        // Draw current
        SDL_SetTextureAlphaMod(bgTexture, (Uint8)((1.0f - fadeAlpha) * 255));
        SDL_RenderCopy(renderer, bgTexture, nullptr, nullptr);
        // Draw next on top
        SDL_SetTextureAlphaMod(nextBgTexture, (Uint8)(fadeAlpha * 255));
        SDL_RenderCopy(renderer, nextBgTexture, nullptr, nullptr);
        SDL_SetTextureAlphaMod(bgTexture, 255); // reset alpha
    } else if (bgTexture) {
        SDL_RenderCopy(renderer, bgTexture, nullptr, nullptr);
    } else {
        SDL_SetRenderDrawColor(renderer, 0, 0, 50, 255);
        SDL_RenderClear(renderer);
    }

    if (!font) return;

    for (size_t i = 0; i < menuItems.size(); i++) {
        SDL_Color color = (i == (size_t)selectedIndex) ? SDL_Color{255,255,0,255} : SDL_Color{255,255,255,255};
        SDL_Surface* surf = TTF_RenderText_Solid(font, menuItems[i].c_str(), color);
        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
        SDL_Rect dst = {900, 200 + (int)i * 100, surf->w, surf->h};
        SDL_FreeSurface(surf);
        SDL_RenderCopy(renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
}

// --- Background texture loader ---
void SceneMenu::loadBackgroundTextureImmediate(const std::string& menuItem) {
    std::string path = bgImages[menuItem];
    if (path.empty()) return;

    if (bgTexture) SDL_DestroyTexture(bgTexture);

    SDL_Surface* surf = IMG_Load(path.c_str());
    if (!surf) {
        std::cerr << "Failed to load background image: " << path << " - " << IMG_GetError() << std::endl;
        return;
    }

    bgTexture = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf);
}

// --- Smooth fade ---
void SceneMenu::startBackgroundFade(const std::string& menuItem) {
    std::string path = bgImages[menuItem];
    if (path.empty()) return;

    if (nextBgTexture) SDL_DestroyTexture(nextBgTexture);

    SDL_Surface* surf = IMG_Load(path.c_str());
    if (!surf) {
        std::cerr << "Failed to load background image: " << path << " - " << IMG_GetError() << std::endl;
        return;
    }

    nextBgTexture = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf);

    fadeAlpha = 0.0f;
    fading = true;
}
