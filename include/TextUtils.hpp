#pragma once
#include <switch.h> // for u64, HidNpadButton_A, etc.
#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

// Struct to hold dynamic text
struct DynamicText {
    SDL_Texture* texture = nullptr;
    SDL_Rect rect = {0,0,0,0};
    std::string currentText;

    // Update texture if text changes
    void update(SDL_Renderer* renderer, TTF_Font* font, const std::string& text, SDL_Color color) {
        if (text == currentText) return;
        currentText = text;

        if (texture) SDL_DestroyTexture(texture);

        SDL_Surface* surface = TTF_RenderText_Solid(font, text.c_str(), color);
        if (!surface) {
            texture = nullptr;
            rect = {0,0,0,0};
            return;
        }

        texture = SDL_CreateTextureFromSurface(renderer, surface);
        rect.w = surface->w;
        rect.h = surface->h;

        SDL_FreeSurface(surface);
    }

    void render(SDL_Renderer* renderer, int x, int y) {
        if (!texture) return;
        rect.x = x;
        rect.y = y;
        SDL_RenderCopy(renderer, texture, nullptr, &rect);
    }

    void destroy() {
        if (texture) {
            SDL_DestroyTexture(texture);
            texture = nullptr;
        }
    }
};
