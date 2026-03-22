#pragma once
#include <switch.h> // for u64, HidNpadButton_A, etc.
#include <memory>
#include <map>
#include <string>
#include <SDL.h>

class Scene;

class SceneManager {
public:
    void addScene(const std::string& name, std::shared_ptr<Scene> scene);
    void switchTo(const std::string& name);
    void handleInput(u64 kDown);
    void update(float deltaTime);
    void render(SDL_Renderer* renderer);
    bool shouldExit = false;
    void requestExit() { shouldExit = true; }
    void clearScenes();
    void stopAllMusic();
private:
    std::map<std::string, std::shared_ptr<Scene>> scenes;
    std::shared_ptr<Scene> currentScene;
};
