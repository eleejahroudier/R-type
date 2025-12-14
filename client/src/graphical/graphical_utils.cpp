/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Thu, Oct, 2025                                                     *
 * Title           - Mirro_Rtype                                                        *
 * Description     -                                                                    *
 *     graphical                                                                        *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ *
 *                                                                                      *
 *             ███████╗██████╗ ██╗████████╗███████╗ ██████╗██╗  ██╗                     *
 *             ██╔════╝██╔══██╗██║╚══██╔══╝██╔════╝██╔════╝██║  ██║                     *
 *             █████╗  ██████╔╝██║   ██║   █████╗  ██║     ███████║                     *
 *             ██╔══╝  ██╔═══╝ ██║   ██║   ██╔══╝  ██║     ██╔══██║                     *
 *             ███████╗██║     ██║   ██║   ███████╗╚██████╗██║  ██║                     *
 *             ╚══════╝╚═╝     ╚═╝   ╚═╝   ╚══════╝ ╚═════╝╚═╝  ╚═╝                     *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ */

#include "graphical.hpp"
#include <algorithm>

bool graphic::Game::loadTexture(const std::string& path, Texture& out)
{
    if (!renderer)
        return false;
    SDL_Surface* surf = IMG_Load(path.c_str());
    if (!surf) {
        std::cerr << "IMG_Load failed: " << IMG_GetError() << " for " << path << std::endl;
        return false;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (!tex) {
        std::cerr << "CreateTextureFromSurface failed: " << SDL_GetError() << std::endl;
        SDL_FreeSurface(surf);
        return false;
    }
    out.tex = tex;
    out.w = surf->w;
    out.h = surf->h;
    SDL_FreeSurface(surf);
    return true;
}

void graphic::Game::unloadTexture(Texture& t)
{
    if (t.tex) {
        SDL_DestroyTexture(t.tex);
        t.tex = nullptr;
        t.w = t.h = 0;
    }
}

SDL_Texture* graphic::Game::getTexture(const std::string& path)
{
    auto it = _textureCache.find(path);
    if (it != _textureCache.end()) {
        return it->second;
    }
    
    SDL_Surface* surf = IMG_Load(path.c_str());
    if (!surf) {
        std::cerr << "Failed to load texture: " << path << " - " << IMG_GetError() << std::endl;
        return nullptr;
    }
    
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf);
    
    if (!tex) {
        std::cerr << "Failed to create texture from surface: " << SDL_GetError() << std::endl;
        return nullptr;
    }
    
    _textureCache[path] = tex;
    return tex;
}

bool graphic::Game::drawTextCenter(const std::string& txt, int cx, int cy, SDL_Color color)
{
    if (!_font || !renderer)
        return false;
    SDL_Surface* surf = TTF_RenderUTF8_Blended(_font, txt.c_str(), color);
    if (!surf)
        return false;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (!tex) {
        SDL_FreeSurface(surf);
        return false;
    }
    SDL_Rect dst{cx - surf->w/2, cy - surf->h/2, surf->w, surf->h};
    SDL_RenderCopy(renderer, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
    return true;
}

bool graphic::Game::drawText(const std::string& txt, int x, int y, SDL_Color color)
{
    if (!_font || !renderer)
        return false;
    SDL_Surface* surf = TTF_RenderUTF8_Blended(_font, txt.c_str(), color);
    if (!surf)
        return false;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (!tex) {
        SDL_FreeSurface(surf);
        return false;
    }
    SDL_Rect dst{x, y, surf->w, surf->h};
    SDL_RenderCopy(renderer, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
    return true;
}

bool graphic::Game::allPlayersDead() const
{
    if (_registry.players.empty())
        return false;
    for (const auto &kv : _registry.players) {
        const auto &p = kv.second;
        if (p.alive)
            return false;
    }
    return true;
}

void graphic::Game::printAllPlayersDebug()
{
    if (_registry.players.empty()) {
        std::cout << "[PLAYERS DEBUG] No players in registry" << std::endl;
        return;
    }
    
    std::cout << "\n========== PLAYERS STATUS ==========\n";
    for (const auto& pair : _registry.players) {
        const auto& player = pair.second;
        std::cout << "Player[" << player.entityId << "] - "
                  << "Name: " << player.name
                  << ", Pos: (" << player.posX << "," << player.posY << ")"
                  << ", Health: " << static_cast<int>(player.health)
                  << ", XP: " << static_cast<int>(player.xp)
                  << ", Level: " << static_cast<int>(player.level)
                  << ", Alive: " << (player.alive ? "Yes" : "No") << std::endl;
    }
    std::cout << "===================================\n" << std::endl;
}
