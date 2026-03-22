#pragma once
#include <switch.h> // for u64, HidNpadButton_A, etc.
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>
#include <string>

class SceneManager; // Forward declaration

class Scene {
public:
    Scene(SceneManager& manager, SDL_Renderer* renderer)
        : sceneManager(manager), renderer(renderer) {}

    virtual ~Scene() {}
    virtual void handleInput(u64 kDown) {}
    virtual void update(float deltaTime) {}
    virtual void render(SDL_Renderer* renderer) {}
    virtual void onEnter() {} // called when scene becomes active
    virtual void onExit() {}  // called when scene is left
    
protected:
    SceneManager& sceneManager;
    SDL_Renderer* renderer;
};
