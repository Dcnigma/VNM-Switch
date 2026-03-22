#include "SceneOption.hpp"
#include "SceneManager.hpp"
#include <SDL_image.h>
#include <switch.h>
#include <cstdio>
#include <fstream>
#include <filesystem>

SceneOption::SceneOption(SceneManager& manager, SDL_Renderer* ren, TTF_Font* f)
    : Scene(manager, ren), renderer(ren), font(f),
      buttonSound(nullptr), bgTexture(nullptr),
      deleteBgTexture(nullptr), creditsBgTexture(nullptr),
      selectedIndex(0), showingConfirm(false), confirmIndex(1),
      fadingModalIn(false), fadingModalOut(false), modalAlpha(0.0f),
      showDeletedMsg(false), deletedMsgTimer(0.0f), deletedMsgAlpha(0.0f),
      showingCredits(false), creditsScrollY(0.0f),
      creditsMusic(nullptr), creditsAlpha(0.0f), creditsVolume(0.0f),
      fadingCreditsIn(false), fadingCreditsOut(false)
{
    menuItems = {"Delete Save Game", "Show Credits", "Back"};

    // Load button sound
    buttonSound = Mix_LoadWAV("audio/pop1.wav");

    // Load main background
    loadBackground("images/options_menu_bg.png");

    // Load delete confirmation background
    SDL_Surface* surfDelete = IMG_Load("images/delete_bg.png");
    if (surfDelete) {
        deleteBgTexture = SDL_CreateTextureFromSurface(renderer, surfDelete);
        SDL_FreeSurface(surfDelete);
    }

    // Load credits background
    SDL_Surface* surfCredits = IMG_Load("images/credits_bg.png");
    if (surfCredits) {
        creditsBgTexture = SDL_CreateTextureFromSurface(renderer, surfCredits);
        SDL_FreeSurface(surfCredits);
    }

    // Prepare credits text
    creditsText = {
        "Game by YourName",
        "Graphics: YourArtist",
        "Music: ComposerName",
        "Thanks for playing!",
        "..."
    };

    // Load credits music
    creditsMusic = Mix_LoadMUS("audio/menu.ogg");
}

SceneOption::~SceneOption() {
    if (buttonSound) Mix_FreeChunk(buttonSound);
    if (bgTexture) SDL_DestroyTexture(bgTexture);
    if (deleteBgTexture) SDL_DestroyTexture(deleteBgTexture);
    if (creditsBgTexture) SDL_DestroyTexture(creditsBgTexture);
    if (deletedMsgTexture) SDL_DestroyTexture(deletedMsgTexture);
    for (auto& t : creditsTextures) if (t) SDL_DestroyTexture(t);
    if (creditsMusic) Mix_FreeMusic(creditsMusic);
}

// --- Helpers ---
void SceneOption::loadBackground(const std::string& path) {
    if (bgTexture) SDL_DestroyTexture(bgTexture);
    SDL_Surface* surf = IMG_Load(path.c_str());
    if (!surf) return;
    bgTexture = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf);
}

// --- Input ---
void SceneOption::handleInput(u64 kDown) {
    if (showingCredits) {
        if (kDown & (HidNpadButton_A | HidNpadButton_B)) closeCredits();
        return;
    }

    if (showingConfirm && !fadingModalIn && !fadingModalOut) {
        if (kDown & HidNpadButton_Left)  confirmIndex = 0;
        if (kDown & HidNpadButton_Right) confirmIndex = 1;
        if (kDown & HidNpadButton_A) {
            if (confirmIndex == 0) performDelete();
            else cancelDeleteConfirm();
        }
        if (kDown & HidNpadButton_B) cancelDeleteConfirm();
        return;
    }

    if (kDown & HidNpadButton_Up) moveUp();
    if (kDown & HidNpadButton_Down) moveDown();
    if (kDown & HidNpadButton_A) performAction();
    if (kDown & HidNpadButton_B) sceneManager.switchTo("menu");
}

// --- Menu navigation ---
void SceneOption::moveUp() {
    selectedIndex--;
    if (selectedIndex < 0) selectedIndex = menuItems.size() - 1;
}

void SceneOption::moveDown() {
    selectedIndex++;
    if (selectedIndex >= (int)menuItems.size()) selectedIndex = 0;
}

// --- Actions ---
void SceneOption::performAction() {
    if (buttonSound) Mix_PlayChannel(-1, buttonSound, 0);

    if (selectedIndex == 0) startDeleteConfirm();
    else if (selectedIndex == 1) startCredits();
    else if (selectedIndex == 2) sceneManager.switchTo("menu");
}

// --- Delete save ---
void SceneOption::startDeleteConfirm() {
    showingConfirm = true;
    fadingModalIn = true;
    modalAlpha = 0.0f;
    confirmIndex = 1; // default No
}

void SceneOption::cancelDeleteConfirm() {
    fadingModalOut = true;
    modalAlpha = 1.0f;
}

void SceneOption::performDelete() {
    const char* savePath = "sdmc:/config/story_save.dat";
    if (std::filesystem::exists(savePath)) {
        std::filesystem::remove(savePath);
    }

    if (deletedMsgTexture) SDL_DestroyTexture(deletedMsgTexture);
    SDL_Color white = {255,255,255,255};
    SDL_Surface* surf = TTF_RenderText_Solid(font, "Save deleted!", white);
    deletedMsgTexture = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf);

    showDeletedMsg = true;
    deletedMsgTimer = 2.0f;
    deletedMsgAlpha = 1.0f;

    // Fade out modal
    fadingModalOut = true;
}

// --- Credits ---
void SceneOption::startCredits() {
    showingCredits = true;
    creditsScrollY = 720.0f;
    creditsAlpha = 0.0f;
    creditsVolume = 0.0f;
    fadingCreditsIn = true;
    fadingCreditsOut = false;

    if (Mix_PlayingMusic()) Mix_HaltMusic();
    if (creditsMusic) Mix_PlayMusic(creditsMusic, -1);

    for (auto& t : creditsTextures) if (t) SDL_DestroyTexture(t);
    creditsTextures.clear();

    SDL_Color white = {255,255,255,255};
    for (auto& line : creditsText) {
        SDL_Surface* surf = TTF_RenderText_Solid(font, line.c_str(), white);
        if (!surf) continue;
        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
        SDL_FreeSurface(surf);
        creditsTextures.push_back(tex);
    }
}

void SceneOption::closeCredits() {
    fadingCreditsOut = true;
    fadingCreditsIn = false;
}

// --- Update ---
void SceneOption::update(float deltaTime) {
    // Modal fade-in
    if (fadingModalIn) {
        modalAlpha += deltaTime * 2.0f;
        if (modalAlpha >= 1.0f) {
            modalAlpha = 1.0f;
            fadingModalIn = false;
        }
    }

    // Modal fade-out
    if (fadingModalOut) {
        modalAlpha -= deltaTime * 2.0f;
        if (modalAlpha <= 0.0f) {
            modalAlpha = 0.0f;
            fadingModalOut = false;
            showingConfirm = false;
        }
    }

    // Deleted message fade
    if (showDeletedMsg) {
        deletedMsgTimer -= deltaTime;
        if (deletedMsgTimer < 1.0f) { // fade last second
            deletedMsgAlpha = deletedMsgTimer;
        }
        if (deletedMsgTimer <= 0.0f) showDeletedMsg = false;
    }

    // Credits scroll & fade
    if (showingCredits) {
        creditsScrollY -= 60.0f * deltaTime;

        // Fade in
        if (fadingCreditsIn) {
            creditsAlpha += deltaTime * 1.5f;
            creditsVolume += deltaTime * 1.5f;
            if (creditsAlpha >= 1.0f) {
                creditsAlpha = 1.0f;
                creditsVolume = 1.0f;
                fadingCreditsIn = false;
            }
        }

        // Auto fade out at end
        float totalHeight = creditsTextures.size() * 60.0f;
        if (!fadingCreditsOut && creditsScrollY + totalHeight < 0) {
            fadingCreditsOut = true;
        }

        if (fadingCreditsOut) {
            creditsAlpha -= deltaTime * 1.5f;
            creditsVolume -= deltaTime * 1.5f;
            if (creditsAlpha <= 0.0f) {
                creditsAlpha = 0.0f;
                creditsVolume = 0.0f;
                fadingCreditsOut = false;
                showingCredits = false;
                if (Mix_PlayingMusic()) Mix_HaltMusic();
                sceneManager.switchTo("option");
            }
        }

        Mix_VolumeMusic((int)(creditsVolume * 128.0f));
    }
}

// --- Render ---
void SceneOption::render(SDL_Renderer* renderer) {
    if (showingCredits) {
        renderCredits(renderer);
        return;
    }

    if (bgTexture && !showingConfirm)
        SDL_RenderCopy(renderer, bgTexture, nullptr, nullptr);

    // Modal
    if (showingConfirm) {
        if (deleteBgTexture) {
            SDL_SetTextureAlphaMod(deleteBgTexture, (Uint8)(modalAlpha * 255));
            SDL_RenderCopy(renderer, deleteBgTexture, nullptr, nullptr);
            SDL_SetTextureAlphaMod(deleteBgTexture, 255);
        }

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_Rect box = {400, 250, 400, 200};
        SDL_SetRenderDrawColor(renderer, 200,0,0,(Uint8)(modalAlpha*255));
        SDL_RenderFillRect(renderer, &box);

        SDL_Color white = {255,255,255,(Uint8)(modalAlpha*255)};
        SDL_Surface* surf = TTF_RenderText_Solid(font, "Delete save?", white);
        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
        SDL_Rect dst = {box.x + 100, box.y + 40, surf->w, surf->h};
        SDL_FreeSurface(surf);
        SDL_RenderCopy(renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);

        SDL_Color yellow = {255,255,0,(Uint8)(modalAlpha*255)};
        SDL_Color yesColor = (confirmIndex==0)? yellow:white;
        SDL_Color noColor  = (confirmIndex==1)? yellow:white;

        surf = TTF_RenderText_Solid(font, "Yes", yesColor);
        tex  = SDL_CreateTextureFromSurface(renderer, surf);
        dst = {box.x + 120, box.y + 120, surf->w, surf->h};
        SDL_FreeSurface(surf);
        SDL_RenderCopy(renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);

        surf = TTF_RenderText_Solid(font, "No", noColor);
        tex  = SDL_CreateTextureFromSurface(renderer, surf);
        dst = {box.x + 280, box.y + 120, surf->w, surf->h};
        SDL_FreeSurface(surf);
        SDL_RenderCopy(renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }

    // Menu
    if (!showingConfirm && !showingCredits) {
        SDL_Color white = {255,255,255,255};
        SDL_Color yellow = {255,255,0,255};
        for (size_t i=0;i<menuItems.size();i++) {
            SDL_Color color = (i==(size_t)selectedIndex)? yellow:white;
            SDL_Surface* surf = TTF_RenderText_Solid(font, menuItems[i].c_str(), color);
            SDL_Texture* tex  = SDL_CreateTextureFromSurface(renderer, surf);
            SDL_Rect dst = {100, 200 + (int)i*60, surf->w, surf->h};
            SDL_FreeSurface(surf);
            SDL_RenderCopy(renderer, tex, nullptr, &dst);
            SDL_DestroyTexture(tex);
        }
    }

    // Deleted message
    if (showDeletedMsg && deletedMsgTexture) {
        int w,h;
        SDL_QueryTexture(deletedMsgTexture, nullptr, nullptr, &w,&h);
        SDL_SetTextureAlphaMod(deletedMsgTexture, (Uint8)(deletedMsgAlpha * 255));
        SDL_Rect dst = {640 - w/2, 360 - h/2, w, h};
        SDL_RenderCopy(renderer, deletedMsgTexture, nullptr, &dst);
        SDL_SetTextureAlphaMod(deletedMsgTexture, 255);
    }
}

// --- Render Credits ---
void SceneOption::renderCredits(SDL_Renderer* renderer) {
    if (creditsBgTexture) {
        SDL_SetTextureAlphaMod(creditsBgTexture, (Uint8)(creditsAlpha*255));
        SDL_RenderCopy(renderer, creditsBgTexture, nullptr, nullptr);
        SDL_SetTextureAlphaMod(creditsBgTexture, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 0,0,0,(Uint8)(creditsAlpha*255));
        SDL_RenderFillRect(renderer, nullptr);
    }

    float y = creditsScrollY;
    for (auto& tex : creditsTextures) {
        if (!tex) continue;
        int w,h;
        SDL_QueryTexture(tex,nullptr,nullptr,&w,&h);
        SDL_SetTextureAlphaMod(tex, (Uint8)(creditsAlpha*255));
        SDL_Rect dst = {100,(int)y,w,h};
        SDL_RenderCopy(renderer, tex,nullptr,&dst);
        y += 60;
    }
}
