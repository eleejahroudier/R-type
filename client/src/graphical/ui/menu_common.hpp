#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

void RenderCopyFCompat(SDL_Renderer* r, SDL_Texture* tex, const SDL_FRect* dst);
SDL_Texture* LoadTexture(SDL_Renderer* r, const std::string& path);
bool MakeTextTexture(
    SDL_Renderer* r,
    TTF_Font* font,
    const char* utf8,
    SDL_Color color,
    SDL_Texture*& outTex,
    int& outW,
    int& outH
);

inline void RenderTextCentered(SDL_Renderer* r, SDL_Texture* tex, int tw, int th, const SDL_FRect& in)
{
    SDL_FRect dst { in.x + (in.w - tw)/2.f, in.y + (in.h - th)/2.f, (float)tw, (float)th };
    RenderCopyFCompat(r, tex, &dst);
}
