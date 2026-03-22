#pragma once
#include <switch.h> // for u64, HidNpadButton_A, etc.
#include <string>
#include <SDL.h>
#include <SDL_mixer.h>

struct StoryPage {
    std::string text;
    std::string backgroundImage;
    std::string musicFile;
};
