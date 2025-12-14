#include "menu_common.hpp"
#include <SDL_image.h>
#include <iostream>

void RenderCopyFCompat(SDL_Renderer* r, SDL_Texture* tex, const SDL_FRect* fdst)
{
#if SDL_VERSION_ATLEAST(2,0,10)
    SDL_RenderCopyF(r, tex, nullptr, fdst);
#else
    SDL_Rect dst{ int(fdst->x), int(fdst->y), int(fdst->w), int(fdst->h) };
    SDL_RenderCopy(r, tex, nullptr, &dst);
#endif
}

SDL_Texture* LoadTexture(
    SDL_Renderer* r,
    const std::string& path)
{
    SDL_Surface* s = IMG_Load(path.c_str());
    if (!s) {
        const char* prefixes[] = {"../", "../../", "../../../"};
        bool loaded = false;
        for (const char* p : prefixes) {
            std::string alt = std::string(p) + path;
            s = IMG_Load(alt.c_str());
            if (s) { loaded = true; break; }
        }
        if (!loaded) {
            std::cerr << "IMG_Load(" << path << "): " << IMG_GetError() << "\n";
            return nullptr;
        }
    }
    SDL_Texture* t = SDL_CreateTextureFromSurface(r, s);
    SDL_FreeSurface(s);
    if (!t) std::cerr << "CreateTextureFromSurface: " << SDL_GetError() << "\n";
    return t;
}

bool MakeTextTexture(
    SDL_Renderer* r,
    TTF_Font* font,
    const char* utf8,
    SDL_Color color,
    SDL_Texture*& outTex,
    int& outW,
    int& outH)
{
    if (outTex) {
        SDL_DestroyTexture(outTex);
        outTex = nullptr;
    }
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, utf8, color);
    if (!surf) {
        std::cerr << "TTF_RenderUTF8_Blended: " << TTF_GetError() << "\n";
        return false;
    }
    outW = surf->w; outH = surf->h;
    outTex = SDL_CreateTextureFromSurface(r, surf);
    SDL_FreeSurface(surf);
    if (!outTex) {
        std::cerr << "CreateTextureFromSurface: " << SDL_GetError() << "\n";
        return false;
    }
    return true;
}
