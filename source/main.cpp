#include <switch.h>
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>
#include <memory>
#include "SceneManager.hpp"
#include "SceneMenu.hpp"
#include "SceneOption.hpp"
#include "SceneStory.hpp"

int main(int argc, char* argv[]) {
    // Initialize romfs and change directory
    romfsInit();
    chdir("romfs:/");

    // Initialize SDL
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    TTF_Init();
    Mix_Init(MIX_INIT_OGG | MIX_INIT_MP3);
    Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024);

    // Create SDL window and renderer
    SDL_Window* window = SDL_CreateWindow("Visual Novel Game",
                                          SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED,
                                          1280, 720, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    // Load font
    TTF_Font* font = TTF_OpenFont("font/LeroyLetteringLightBeta01.ttf", 24);

    // Initialize NPad (Joy-Con / Pro Controller)
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);

    // Initialize SceneManager and scenes
    SceneManager manager;
    manager.addScene("menu", std::make_shared<SceneMenu>(manager, renderer, font));
    manager.addScene("option", std::make_shared<SceneOption>(manager, renderer, font));
    manager.addScene("story", std::make_shared<SceneStory>(manager, renderer, font, "story.json"));

    manager.switchTo("menu");

    // Main loop
    while (appletMainLoop() && !manager.shouldExit) {
        // Scan controller input
        padUpdate(&pad);
        u64 kDown = padGetButtonsDown(&pad);

        // Scene input, update, render
        manager.handleInput(kDown);
        manager.update(0.016f); // ~60 FPS
        manager.render(renderer);
        SDL_RenderPresent(renderer);

        SDL_Delay(16); // simple frame limit
    }
    // Main loop ended
    manager.clearScenes();

    // === Cleanup in correct order ===
    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    TTF_CloseFont(font);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    // Quit audio AFTER freeing sounds
    Mix_CloseAudio();
    Mix_Quit();
    TTF_Quit();
    SDL_Quit();

    romfsExit();
    return 0;
}
