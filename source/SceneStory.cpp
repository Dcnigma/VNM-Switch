#include <switch.h> // for HidNpadButton_*
#include "SceneStory.hpp"
#include "SceneManager.hpp"
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
#include <sys/stat.h>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <ctime>


using json = nlohmann::json;

// Helpers
bool ensureConfigFolder() {
    struct stat st = {0};
    if (stat("sdmc:/config", &st) == -1) {
        if (mkdir("sdmc:/config", 0777) != 0) {
            std::cerr << "Failed to create config folder: " << strerror(errno) << std::endl;
            return false;
        }
    }
    return true;
}

std::string xorCryptStatic(const std::string& data, char key = 'K') {
    std::string out = data;
    for (auto &c : out) c ^= key;
    return out;
}


std::string SceneStory::encryptDecrypt(const std::string& input, char key)
{
    std::string output = input;
    for (size_t i = 0; i < input.size(); ++i)
    {
        output[i] = input[i] ^ key; // simple XOR encryption/decryption
    }
    return output;
}

// --------------------- Save/Load ---------------------
void SceneStory::saveProgress() {
    if (!ensureConfigFolder()) return;
    const std::string path = "sdmc:/config/story_save.dat";

    nlohmann::json j;
    j["version"] = 1;
    j["page"] = currentPage;
    j["charIndex"] = charIndex;
    j["selectedChoiceIndex"] = selectedChoiceIndex;
    j["savedAt"] = static_cast<long long>(time(nullptr));

    // save inventory
    j["inventory"] = json::array();
    for (const auto& item : inventory) {
        j["inventory"].push_back(item.id);
    }

    std::string plain = j.dump();
    std::string encrypted = encryptDecrypt(plain, 'K');

    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        std::cerr << "Failed to open save file for writing: " << path << std::endl;
        return;
    }
    file.write(encrypted.data(), static_cast<std::streamsize>(encrypted.size()));
    file.close();
}


void SceneStory::loadProgress() {
    const std::string path = "sdmc:/config/story_save.dat";
    ensureConfigFolder();
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        currentPage = 0; charIndex = 0; selectedChoiceIndex = 0; inventory.clear();
        saveProgress();
        return;
    }

    file.seekg(0, std::ios::end);
    std::streampos fsize = file.tellg();
    if (fsize <= 0) {
        currentPage = 0; charIndex = 0; selectedChoiceIndex = 0; inventory.clear();
        saveProgress();
        return;
    }
    file.seekg(0, std::ios::beg);

    std::string encrypted((size_t)fsize, '\0');
    file.read(&encrypted[0], fsize);
    file.close();

    std::string plain = encryptDecrypt(encrypted, 'K');
    try {
        auto j = json::parse(plain);
        currentPage = j.value("page", 0);
        charIndex = j.value("charIndex", 0);
        selectedChoiceIndex = j.value("selectedChoiceIndex", 0);

        // load inventory
        inventory.clear();
        if (j.contains("inventory") && j["inventory"].is_array()) {
            for (const auto& id : j["inventory"]) {
                auto it = allItems.find(id.get<std::string>());
                if (it != allItems.end()) inventory.push_back(it->second);
            }
        }

        if (currentPage < 0 || currentPage >= (int)pages.size()) currentPage = 0;
    } catch (const std::exception& ex) {
        std::cerr << "Failed to parse save: " << ex.what() << std::endl;
        currentPage = charIndex = selectedChoiceIndex = 0;
        inventory.clear();
        saveProgress();
    }
}


// === Constructor / Destructor ===
SceneStory::SceneStory(SceneManager& manager, SDL_Renderer* renderer, TTF_Font* font, const std::string& jsonPath)
    : Scene(manager, renderer), manager(manager), renderer(renderer), font(font),
      currentPage(0), charIndex(0), waitingForChoice(false),
      selectedChoiceIndex(0), bgTexture(nullptr), bgMusic(nullptr),
      fadeAlpha(255.0f), fadingIn(true), scrollTimer(0.0f),
      scrollDelay(0.02f), scrollSpeed(30.0f), textAlpha(0.0f),
      textFadeSpeed(800.0f), pageTimer(0.0f), currentMusicFile(""),
      oldBgMusic(nullptr), pendingFreeOldMusic(false)
{
    // load optional feedback/use sounds (you can change files)
    feedbackSound = Mix_LoadWAV("audio/pop2.wav");
    if (!feedbackSound) std::cerr << "Failed to load pop2.wav: " << Mix_GetError() << std::endl;

    useSound = Mix_LoadWAV("audio/pop1.wav");
    if (!useSound) std::cerr << "Failed to load pop1.wav: " << Mix_GetError() << std::endl;

    loadStoryFromJSON(jsonPath);
    loadProgress();
    loadPage(currentPage);
}

SceneStory::~SceneStory() {
    stopAllSounds();
    if (bgTexture) SDL_DestroyTexture(bgTexture);
    if (bgMusic) Mix_FreeMusic(bgMusic);
    if (oldBgMusic) Mix_FreeMusic(oldBgMusic);
    if (feedbackSound) Mix_FreeChunk(feedbackSound);
    if (useSound) Mix_FreeChunk(useSound);
    for (auto tex : charTextures) if (tex) SDL_DestroyTexture(tex);
    // temporaryChunks freed in stopAllSounds()
}

// --------------------- JSON Story Loader ---------------------
void SceneStory::loadStoryFromJSON(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Failed to open story JSON: " << path << std::endl;
        return;
    }

    json j;
    try {
        file >> j;
    } catch (const std::exception& ex) {
        std::cerr << "Error parsing JSON " << path << ": " << ex.what() << std::endl;
        return;
    }

    loadItemsFromJson(j);

    pages.clear();
    for (auto& page : j["pages"]) {
        StoryPage sp;
        sp.text = page.value("text", "");
        sp.bgImage = page.value("bgImage", "");
        sp.musicFile = page.value("musicFile", "");
        sp.musicFadeIn = page.value("musicFadeIn", 0.0f);
        sp.musicFadeOut = page.value("musicFadeOut", 0.0f);
        sp.stopMusic = page.value("stopMusic", false);

        if (page.contains("soundEffects")) {
            for (auto& se : page["soundEffects"]) {
                TimedSound ts;
                ts.file = se.value("file", "");
                ts.delay = se.value("delay", 0.0f);
                ts.played = false;
                ts.chunk = nullptr;
                sp.soundEffects.push_back(ts);
            }
        }

        if (page.contains("choices")) {
            for (auto& c : page["choices"]) {
                Choice ch;
                ch.text = c.value("text", "");
                ch.nextPage = c.value("nextPage", 0);
                ch.itemForChoice = c.value("itemForChoice", "");
                ch.requiresForChoice = c.value("requiresForChoice", "");
                sp.choices.push_back(ch);
            }
        }
        if (page.contains("useItems")) {
            for (auto& u : page["useItems"]) {
                UseItemEntry ue;
                ue.item = u.value("item", "");
                ue.successText = u.value("successText", "");
                ue.successSound = u.value("successSound", "");
                ue.nextPage = u.value("nextPage", -1);
                ue.failText = u.value("failText", "");
                ue.failSound = u.value("failSound", "");
                sp.useItems.push_back(ue);
            }
        }
        pages.push_back(sp);
    }
}

// --------------------- Page Handling ---------------------
void SceneStory::loadPage(int index) {
    if (index < 0 || index >= (int)pages.size()) {
        std::cerr << "Invalid page index: " << index << std::endl;
        manager.switchTo("menu");
        return;
    }
    stopAllSounds();
    currentPage = index;
    charIndex = 0;
    scrollTimer = 0.0f;
    pageTimer = 0.0f;
    waitingForChoice = false;
    selectedChoiceIndex = 0;

    // Clear previous textures
    for (auto tex : charTextures) if (tex) SDL_DestroyTexture(tex);
    charTextures.clear();
    charAlphas.clear();

    // Pre-render all characters (note: this is ASCII-per-char approach — works like original)
    const std::string& text = pages[currentPage].text;
    for (char c : text) {
        char ch[2] = {c, 0};
        SDL_Color color = {255, 255, 255, 255};
        SDL_Surface* surf = TTF_RenderText_Blended(font, ch, color);
        if (!surf) {
            charTextures.push_back(nullptr);
            charAlphas.push_back(0.0f);
            continue;
        }
        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
        SDL_FreeSurface(surf);
        charTextures.push_back(tex);
        charAlphas.push_back(0.0f);
    }

    // Load background
    if (bgTexture) SDL_DestroyTexture(bgTexture);
    bgTexture = nullptr;
    if (!pages[currentPage].bgImage.empty()) {
        SDL_Surface* surf = IMG_Load(pages[currentPage].bgImage.c_str());
        if (surf) {
            bgTexture = SDL_CreateTextureFromSurface(renderer, surf);
            SDL_FreeSurface(surf);
        } else {
            std::cerr << "Failed to load bg image: " << pages[currentPage].bgImage << " - " << IMG_GetError() << std::endl;
        }
    }

    scheduleSoundEffects(pages[currentPage]);
    playPageMusic(pages[currentPage]);
}

// --------------------- Sound / Music ---------------------
void SceneStory::scheduleSoundEffects(const StoryPage& page) {
    for (auto& ts : page.soundEffects) {
        TimedSound t = ts;
        t.chunk = Mix_LoadWAV(t.file.c_str());
        if (!t.chunk) {
            std::cerr << "Failed to load timed sound: " << t.file << " - " << Mix_GetError() << std::endl;
        }
        t.played = false;
        activeSounds.push_back(t);
    }
}

// Non-blocking music switching:
// - If stopMusic is requested we fade out and clear pendingMusicToPlay
// - If new music is requested while current is playing, we set pendingMusicToPlay and wait until fade finishes (in update())
void SceneStory::playPageMusic(const StoryPage& page) {
    // Stop music immediately (with a fade) if requested
    if (page.stopMusic) {
        if (Mix_PlayingMusic()) Mix_FadeOutMusic(static_cast<int>(page.musicFadeOut * 1000));
        // schedule to free existing music and not play any new
        pendingStopMusic = true;
        pendingMusicToPlay.clear();
        pendingFreeOldMusic = true;
        if (bgMusic) { oldBgMusic = bgMusic; bgMusic = nullptr; currentMusicFile.clear(); }
        return;
    }

    // If same music already playing, nothing to do
    if (!page.musicFile.empty() && bgMusic && currentMusicFile == page.musicFile) return;

    // If music currently playing, request fade-out and set pendingMusicToPlay
    if (Mix_PlayingMusic() && bgMusic) {
        float fadeOut = page.musicFadeOut;
        Mix_FadeOutMusic(static_cast<int>(fadeOut * 1000));
        // move current to old, mark pending
        oldBgMusic = bgMusic;
        bgMusic = nullptr;
        pendingFreeOldMusic = true;
        pendingMusicToPlay = page.musicFile;
        pendingMusicFadeIn = page.musicFadeIn;
        pendingStopMusic = false;
        return;
    }

    // If no music playing, free old if any and immediately load/play requested music
    if (oldBgMusic && !Mix_PlayingMusic() && pendingFreeOldMusic) {
        Mix_FreeMusic(oldBgMusic);
        oldBgMusic = nullptr;
        pendingFreeOldMusic = false;
    }

    if (page.musicFile.empty()) {
        // nothing to play
        currentMusicFile.clear();
        return;
    }

    // load and play new music
    bgMusic = Mix_LoadMUS(page.musicFile.c_str());
    if (!bgMusic) {
        std::cerr << "Failed to load music: " << page.musicFile << " " << Mix_GetError() << std::endl;
        currentMusicFile.clear();
        return;
    }
    currentMusicFile = page.musicFile;
    if (page.musicFadeIn > 0.0f) Mix_FadeInMusic(bgMusic, -1, static_cast<int>(page.musicFadeIn * 1000));
    else Mix_PlayMusic(bgMusic, -1);
}

// playChunkSound: load chunk, play it, keep pointer in temporaryChunks until stopAllSounds frees it
void SceneStory::playChunkSound(const std::string& path) {
    if (path.empty()) return;
    Mix_Chunk* chunk = Mix_LoadWAV(path.c_str());
    if (!chunk) {
        std::cerr << "Failed to load chunk: " << path << " " << Mix_GetError() << std::endl;
        return;
    }
    Mix_PlayChannel(-1, chunk, 0);
    temporaryChunks.push_back(chunk);
}

// --------------------- Lifecycle ---------------------
void SceneStory::onEnter() { if (currentPage >= 0 && currentPage < (int)pages.size()) playPageMusic(pages[currentPage]); }
void SceneStory::onExit() { if (bgMusic) Mix_FadeOutMusic(500); }

// --------------------- Input ---------------------
void SceneStory::openInventory() { showInventory = true; selectedInventoryIndex = 0; }
void SceneStory::closeInventory() { showInventory = false; }

//--------------------- Inventory use ---------------------
void SceneStory::useSelectedInventoryItem() {
    if (inventory.empty() || selectedInventoryIndex < 0 || selectedInventoryIndex >= (int)inventory.size()) {
        itemFeedback = "Nothing selected";
        itemFeedbackTimer = itemFeedbackDuration;
        if (feedbackSound) Mix_PlayChannel(-1, feedbackSound, 0);
        return;
    }

    InventoryItem& sel = inventory[selectedInventoryIndex];
    StoryPage& page = pages[currentPage];

    // Check if item can trigger a choice
    for (const Choice& c : page.choices) {
        if (!c.requiresForChoice.empty() && c.requiresForChoice == sel.id) {
            if (useSound) Mix_PlayChannel(-1, useSound, 0);
            if (c.nextPage >= 0 && c.nextPage < (int)pages.size()) {
                loadPage(c.nextPage);
                saveProgress();
            } else {
                itemFeedback = "It doesn't do anything...";
                itemFeedbackTimer = itemFeedbackDuration;
                if (feedbackSound) Mix_PlayChannel(-1, feedbackSound, 0);
            }
            // Close inventory after use
            showInventory = false;
            selectingInventoryItem = false;
            return;
        }
    }

    // Check UseItemEntry for success/fail
    for (auto it = page.useItems.begin(); it != page.useItems.end(); ++it) {
        if (it->item != sel.id) continue;

        // Success case
        if (!it->successText.empty()) {
            itemFeedback = it->successText;
            itemFeedbackTimer = itemFeedbackDuration;

            if (!it->successSound.empty()) {
                Mix_Chunk* chunk = Mix_LoadWAV(it->successSound.c_str());
                if (chunk) { Mix_PlayChannel(-1, chunk, 0); Mix_FreeChunk(chunk); }
            }

            // Remove item from inventory
            inventory.erase(
                std::remove_if(inventory.begin(), inventory.end(),
                               [&](const InventoryItem& i){ return i.id == sel.id; }),
                inventory.end()
            );

            // Close inventory
            showInventory = false;
            selectingInventoryItem = false;

            if (it->nextPage >= 0) loadPage(it->nextPage);
        }
        // Failure case
        else {
            if (!it->failText.empty()) itemFeedback = it->failText;
            else itemFeedback = "Nothing happens...";
            itemFeedbackTimer = itemFeedbackDuration;

            if (!it->failSound.empty()) {
                Mix_Chunk* chunk = Mix_LoadWAV(it->failSound.c_str());
                if (chunk) { Mix_PlayChannel(-1, chunk, 0); Mix_FreeChunk(chunk); }
            } else if (feedbackSound) {
                Mix_PlayChannel(-1, feedbackSound, 0);
            }

            // Close inventory even on failure
            showInventory = false;
            selectingInventoryItem = false;
        }

        return;
    }

    // Fallback if no matching useItemEntry
    itemFeedback = sel.useFeedback.empty() ? "You can't use that here." : sel.useFeedback;
    itemFeedbackTimer = itemFeedbackDuration;

    if (!sel.useSoundFile.empty()) {
        Mix_Chunk* chunk = Mix_LoadWAV(sel.useSoundFile.c_str());
        if (chunk) { Mix_PlayChannel(-1, chunk, 0); Mix_FreeChunk(chunk); }
    } else if (feedbackSound) {
        Mix_PlayChannel(-1, feedbackSound, 0);
    }

    // Close inventory after fallback
    showInventory = false;
    selectingInventoryItem = false;
}


// Toggle inventory
void SceneStory::handleInput(u64 kDown) {

    // --- Save button ---
    if (kDown & HidNpadButton_X) {
        saveProgress();
        itemFeedback = "Game Saved!";
        itemFeedbackTimer = itemFeedbackDuration;
        if (useSound) Mix_PlayChannel(-1, useSound, 0);
    }

    // --- Toggle inventory ---
    if (kDown & HidNpadButton_Plus) {
        showInventory = !showInventory;
        selectingInventoryItem = showInventory;
        return;
    }

    // --- Inventory navigation and use ---
    if (showInventory && selectingInventoryItem && !inventory.empty()) {
        if (kDown & HidNpadButton_Up)
            selectedInventoryIndex = (selectedInventoryIndex - 1 + (int)inventory.size()) % (int)inventory.size();
        else if (kDown & HidNpadButton_Down)
            selectedInventoryIndex = (selectedInventoryIndex + 1) % (int)inventory.size();
        else if (kDown & HidNpadButton_A) {
            useSelectedInventoryItem();
            selectingInventoryItem = false;  // stop selection after using
            return;
        }
        else if (kDown & HidNpadButton_B) {
            selectingInventoryItem = false; // cancel selection
            return;
        }
        return; // ignore other inputs while selecting inventory
    }

    StoryPage& page = pages[currentPage];
    bool requiresItemUse = !page.useItems.empty(); // block A skipping if this page needs item

    // --- Story input ---
    if (!requiresItemUse) {
        if (waitingForChoice) {
            if (kDown & HidNpadButton_Up)
                selectedChoiceIndex = (selectedChoiceIndex - 1 + (int)page.choices.size()) % (int)page.choices.size();
            else if (kDown & HidNpadButton_Down)
                selectedChoiceIndex = (selectedChoiceIndex + 1) % (int)page.choices.size();
            else if (kDown & HidNpadButton_A)
                selectChoice();
        } else {
            if (kDown & HidNpadButton_A) {
                if (charIndex < (int)page.text.size()) {
                    charIndex = (int)page.text.size(); // reveal all instantly
                    if (!page.choices.empty()) waitingForChoice = true;
                } else {
                    saveProgress();
                    nextPage();
                }
            }
        }
    } else {
        // Page requires item use: A cannot skip
        // Optionally open inventory quickly
        if (kDown & HidNpadButton_A) {
            itemFeedback = "You need to use an item here.";
            itemFeedbackTimer = itemFeedbackDuration;
            if (feedbackSound) Mix_PlayChannel(-1, feedbackSound, 0);
        }
    }

    // --- Exit to menu ---
    if (kDown & HidNpadButton_B) manager.switchTo("menu");
}

// --------------------- Update / Render ---------------------
void SceneStory::update(float deltaTime) {
    pageTimer += deltaTime;

    // timed sounds
    for (auto& ts : activeSounds) {
        if (!ts.played && pageTimer >= ts.delay) {
            if (ts.chunk) Mix_PlayChannel(-1, ts.chunk, 0);
            ts.played = true;
        }
    }

    // handle pending music: if old music was fading and now stopped -> free it and play pending
    if (pendingFreeOldMusic && oldBgMusic && !Mix_PlayingMusic()) {
        Mix_FreeMusic(oldBgMusic);
        oldBgMusic = nullptr;
        pendingFreeOldMusic = false;
        // if a new music file was requested, load it now
        if (!pendingMusicToPlay.empty()) {
            StoryPage dummy;
            // load immediately (we don't have StoryPage here): directly load & play
            bgMusic = Mix_LoadMUS(pendingMusicToPlay.c_str());
            if (!bgMusic) {
                std::cerr << "Failed to load pending music: " << pendingMusicToPlay << " " << Mix_GetError() << std::endl;
                currentMusicFile.clear();
            } else {
                currentMusicFile = pendingMusicToPlay;
                if (pendingMusicFadeIn > 0.0f) Mix_FadeInMusic(bgMusic, -1, static_cast<int>(pendingMusicFadeIn * 1000));
                else Mix_PlayMusic(bgMusic, -1);
            }
            pendingMusicToPlay.clear();
            pendingMusicFadeIn = 0.0f;
        } else if (pendingStopMusic) {
            // nothing to do: stopMusic requested
            currentMusicFile.clear();
            pendingStopMusic = false;
        }
    }

    if (currentPage < 0 || currentPage >= (int)pages.size()) return;

    int textLength = (int)pages[currentPage].text.size();
    if (charIndex < textLength) {
        scrollTimer += deltaTime * scrollSpeed;
        int charsToReveal = (int)scrollTimer;
        scrollTimer -= charsToReveal;
        charIndex = std::min(charIndex + charsToReveal, textLength);
    } else if (!pages[currentPage].choices.empty()) {
        waitingForChoice = true;
    }

    for (int i = 0; i < charIndex && i < (int)charAlphas.size(); ++i) {
        if (charAlphas[i] < 255.0f) {
            charAlphas[i] += textFadeSpeed * deltaTime;
            if (charAlphas[i] > 255.0f) charAlphas[i] = 255.0f;
        }
    }

    // feedback timer
    if (itemFeedbackTimer > 0.0f) {
        itemFeedbackTimer -= deltaTime;
        if (itemFeedbackTimer <= 0.0f) {
            itemFeedback.clear();
            itemFeedbackTimer = 0.0f;
        }
    }
}

void SceneStory::render(SDL_Renderer* renderer) {
    // background
    if (bgTexture) {
        SDL_SetTextureAlphaMod(bgTexture, (Uint8)fadeAlpha);
        SDL_RenderCopy(renderer, bgTexture, nullptr, nullptr);
    } else {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
    }

    // text
    if (font && currentPage >= 0 && currentPage < (int)pages.size()) {
        int x = 40, y = 500;
        for (size_t i = 0; i < charTextures.size() && i < charAlphas.size(); ++i) {
            if (!charTextures[i]) continue;
            if (pages[currentPage].text[i] == '\n') { x = 40; y += 32; continue; }
            SDL_SetTextureAlphaMod(charTextures[i], (Uint8)charAlphas[i]);
            SDL_Rect dst = { x, y, 0, 0 };
            SDL_QueryTexture(charTextures[i], nullptr, nullptr, &dst.w, &dst.h);
            SDL_RenderCopy(renderer, charTextures[i], nullptr, &dst);
            x += dst.w; if (x > 1240) { x = 40; y += 32; }
        }

        // choices
        if (waitingForChoice) {
            for (size_t i = 0; i < pages[currentPage].choices.size(); ++i) {
                const Choice& c = pages[currentPage].choices[i];
                bool hasReq = c.requiresForChoice.empty() || hasItem(c.requiresForChoice);
                SDL_Color color = !hasReq ? SDL_Color{128,128,128,255} : (i == (size_t)selectedChoiceIndex ? SDL_Color{255,255,0,255} : SDL_Color{255,255,255,255});
                SDL_Surface* cs = TTF_RenderText_Blended(font, c.text.c_str(), color);
                if (cs) {
                    SDL_Texture* t = SDL_CreateTextureFromSurface(renderer, cs);
                    SDL_Rect dst = { 100, 600 + (int)i * 40, cs->w, cs->h };
                    SDL_FreeSurface(cs);
                    SDL_RenderCopy(renderer, t, nullptr, &dst);
                    SDL_DestroyTexture(t);
                }
            }
        }

        // inventory UI
        if (showInventory && !inventory.empty()) {
            // Semi-transparent background
            SDL_Rect box = { 40, 150, 400, (int)inventory.size() * 40 + 20 };
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 180);
            SDL_RenderFillRect(renderer, &box);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

            int yStart = 160;
            for (size_t i = 0; i < inventory.size(); ++i) {
                const auto& item = inventory[i];
                SDL_Color color = (selectingInventoryItem && i == selectedInventoryIndex)
                                  ? SDL_Color{255,255,0,255} // selected
                                  : SDL_Color{255,255,255,255};

                SDL_Surface* surf = TTF_RenderText_Blended(font, item.name.c_str(), color);
                if (surf) {
                    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
                    SDL_Rect dst = { 60, yStart + (int)i * 40, surf->w, surf->h };
                    SDL_FreeSurface(surf);
                    SDL_RenderCopy(renderer, tex, nullptr, &dst);
                    SDL_DestroyTexture(tex);
                }
            }
        }


        // item-use feedback text
        if (!itemFeedback.empty() && itemFeedbackTimer > 0.0f) {
            SDL_Color c = {255,255,255,255};
            SDL_Surface* surf = TTF_RenderText_Blended(font, itemFeedback.c_str(), c);
            if (surf) {
                SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
                SDL_Rect dst = { 50, 420, surf->w, surf->h };
                SDL_FreeSurface(surf);
                SDL_RenderCopy(renderer, tex, nullptr, &dst);
                SDL_DestroyTexture(tex);
            }
        }
      }
}
// --------------------- Pages / Choices ---------------------
void SceneStory::nextPage() {
    if (pages[currentPage].choices.empty()) {
        if (currentPage + 1 < (int)pages.size()) { loadPage(currentPage + 1); saveProgress(); }
        else { saveProgress(); manager.switchTo("menu"); }
    } else {
        waitingForChoice = true;
    }
}

void SceneStory::selectChoice() {
    StoryPage& page = pages[currentPage];
    if (page.choices.empty()) return;

    Choice& c = page.choices[selectedChoiceIndex];

    // Check if player has required item
    if (!c.requiresForChoice.empty() && !hasItem(c.requiresForChoice)) {
        itemFeedback = "You don't have what you need.";
        itemFeedbackTimer = itemFeedbackDuration;
        if (feedbackSound) Mix_PlayChannel(-1, feedbackSound, 0);
        return;
    }

    // Add item if this choice grants one
    if (!c.itemForChoice.empty()) {
        addItem(c.itemForChoice);

        // Remove this choice so it can't be picked again
        page.choices.erase(page.choices.begin() + selectedChoiceIndex);

        // Adjust selectedChoiceIndex to remain valid
        if (selectedChoiceIndex >= (int)page.choices.size())
            selectedChoiceIndex = (int)page.choices.size() - 1;

        // Stay on current page
        waitingForChoice = !page.choices.empty();
        return; // exit early, do not load next page
    }

    // Normal choice progression
    int next = c.nextPage;
    if (next < 0 || next >= (int)pages.size()) {
        manager.switchTo("menu");
        return;
    }

    loadPage(next);
    saveProgress();
}


// --------------------- Inventory ---------------------
void SceneStory::loadItemsFromJson(const json& j) {
    if (!j.contains("items")) return;
    for (auto& itemJson : j["items"]) {
        InventoryItem item;
        item.id = itemJson.value("id", "");
        item.name = itemJson.value("name", "");
        item.description = itemJson.value("description", "");
        item.useFeedback = itemJson.value("useFeedback", "");       // NEW
        item.useSoundFile = itemJson.value("useSoundFile", "");     // NEW
        if (!item.id.empty()) allItems[item.id] = item;
    }
}

bool SceneStory::hasItem(const std::string& itemId) const {
    return std::any_of(inventory.begin(), inventory.end(), [&](const InventoryItem& i){ return i.id == itemId; });
}

void SceneStory::addItem(const std::string& itemId) {
    if (itemId.empty()) return;
    if (hasItem(itemId)) return;
    auto it = allItems.find(itemId);
    if (it != allItems.end()) {
        inventory.push_back(it->second);
        // optional feedback
        itemFeedback = "Picked up: " + it->second.name;
        itemFeedbackTimer = itemFeedbackDuration;
        if (useSound) Mix_PlayChannel(-1, useSound, 0);
    }
}

// --------------------- Sounds ---------------------
void SceneStory::stopAllSounds() {
    Mix_HaltChannel(-1);
    for (auto& ts : activeSounds) if (ts.chunk) { Mix_FreeChunk(ts.chunk); ts.chunk = nullptr; }
    activeSounds.clear();

    for (auto* c : temporaryChunks) {
        Mix_FreeChunk(c);
    }
    temporaryChunks.clear();
}
