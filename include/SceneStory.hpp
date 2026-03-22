#pragma once
#include <switch.h> // for HidNpadButton_*
#include "Scene.hpp"
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <nlohmann/json.hpp>

struct TimedSound {
    std::string file;
    float delay;
    bool played;
    Mix_Chunk* chunk;
};

struct InventoryItem {
    std::string id;
    std::string name;
    std::string description;
    std::string useFeedback;      // optional message when used
    std::string useSoundFile;     // optional sound when used
};

struct UseItemEntry {
    std::string item;
    std::string successText;
    std::string successSound;
    int nextPage = -1;
    std::string failText;
    std::string failSound;
};

struct Choice {
    std::string text;
    int nextPage = -1;
    std::string itemForChoice;
    std::string requiresForChoice;
};

struct StoryPage {
    std::string text;
    std::string bgImage;
    std::string musicFile;
    float musicFadeIn = 0.0f;
    float musicFadeOut = 0.0f;
    bool stopMusic = false;
    std::vector<TimedSound> soundEffects;
    std::vector<Choice> choices;
    std::vector<UseItemEntry> useItems;
};

class SceneStory : public Scene {
public:
    SceneStory(SceneManager& manager, SDL_Renderer* renderer, TTF_Font* font, const std::string& jsonPath);
    ~SceneStory();

    void handleInput(u64 kDown) override;
    void update(float deltaTime) override;
    void render(SDL_Renderer* renderer) override;
    virtual void onEnter() override;
    virtual void onExit() override;

    // inventory
    void addItem(const std::string& itemId);
    bool hasItem(const std::string& itemId) const;
    void loadItemsFromJson(const nlohmann::json& j);

private:
    // story / pages
    void loadStoryFromJSON(const std::string& path);
    void loadPage(int index);
    void nextPage();
    void selectChoice();

    // sound / music
    void stopAllSounds();
    void playPageMusic(const StoryPage& page);
    void scheduleSoundEffects(const StoryPage& page);
    void playChunkSound(const std::string& path);   // implemented - keeps chunks until freed

    // save/load
    void saveProgress();
    void loadProgress();
    std::string encryptDecrypt(const std::string& data, char key = 'K');  // implemented

    // inventory internals
    void openInventory();
    void closeInventory();
    void useSelectedInventoryItem();

    // general vars
    std::string currentMusicFile;

    // for non-blocking music switching:
    std::string pendingMusicToPlay;
    float pendingMusicFadeIn = 0.0f;
    bool pendingStopMusic = false;
    Mix_Music* bgMusic = nullptr;
    Mix_Music* oldBgMusic = nullptr;
    bool pendingFreeOldMusic = false;

    SceneManager& manager;
    SDL_Renderer* renderer;
    TTF_Font* font;

    std::vector<StoryPage> pages;
    int currentPage = 0;

    // text rendering per-character
    std::vector<SDL_Texture*> charTextures;
    std::vector<float> charAlphas;
    int charIndex = 0;

    // choices / flow
    bool waitingForChoice = false;
    int selectedChoiceIndex = 0;

    // graphics / audio
    SDL_Texture* bgTexture = nullptr;
    float fadeAlpha = 255.0f;

    // text scroll/fade
    bool fadingIn = true;
    float scrollTimer = 0.0f;
    float scrollDelay = 0.02f;
    float scrollSpeed = 30.0f;
    float textAlpha = 0.0f;
    float textFadeSpeed = 800.0f;
    float pageTimer = 0.0f;

    // sounds
    std::vector<TimedSound> activeSounds;
    std::vector<Mix_Chunk*> temporaryChunks; // keep chunks until freed in stopAllSounds()

    // inventory system
    std::vector<InventoryItem> inventory;
    bool showInventory = false;
    bool selectingInventoryItem = false;
    int selectedInventoryIndex = 0;
    std::unordered_map<std::string, InventoryItem> allItems;

    // feedback overlay
    std::string itemFeedback;
    float itemFeedbackTimer = 0.0f;
    float itemFeedbackDuration = 2.0f;
    Mix_Chunk* feedbackSound = nullptr;
    Mix_Chunk* useSound = nullptr;
};
