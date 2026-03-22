#include "SceneManager.hpp"
#include "Scene.hpp"

void SceneManager::addScene(const std::string& name, std::shared_ptr<Scene> scene) {
    scenes[name] = scene;
}

void SceneManager::switchTo(const std::string& name) {
    auto it = scenes.find(name);
    if (it != scenes.end()) {
        // Call onExit for the old scene
        if (currentScene) currentScene->onExit();

        // Switch scene
        currentScene = it->second;

        // Call onEnter for the new scene
        if (currentScene) currentScene->onEnter();
    }
}

void SceneManager::handleInput(u64 kDown) {
    if (currentScene) currentScene->handleInput(kDown);
}

void SceneManager::update(float deltaTime) {
    if (currentScene) currentScene->update(deltaTime);
}

void SceneManager::render(SDL_Renderer* renderer) {
    if (currentScene) currentScene->render(renderer);
}

void SceneManager::clearScenes() {
    currentScene.reset();
    scenes.clear();
}
void SceneManager::stopAllMusic() {
    if (Mix_PlayingMusic()) Mix_HaltMusic();
}
