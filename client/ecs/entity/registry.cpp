#include "registry.hpp"
#include "../system/blink.system.hpp"
#include <iostream>
#include <SDL.h>
#include <SDL_image.h>
#include <unordered_map>
#include <string>

void ecs::entity::upsert(const components::Player &c)
{
    if (c.entityId == 0)
        return;
    players[c.entityId] = c;
}

void ecs::entity::upsert(const components::Enemy &c)
{
    if (c.entityId == 0)
        return;
    enemies[c.entityId] = c;
}

void ecs::entity::upsert(const components::Projectile &c)
{
    if (c.entityId == 0)
        return;
    projectiles[c.entityId] = c;
}

void ecs::entity::upsert(const components::Sprite &c)
{
    if (c.entityId == 0)
        return;
    sprites[c.entityId] = c;
}

void ecs::entity::upsert(const std::vector<components::Player> &list)
{
    for (auto &c : list)
        upsert(c);
}

void ecs::entity::upsert(const std::vector<components::Enemy> &list)
{
    for (auto &c : list)
        upsert(c);
}

void ecs::entity::upsert(const std::vector<components::Projectile> &list)
{
    for (auto &c : list)
        upsert(c);
}

void ecs::entity::upsert(const std::vector<components::Sprite> &list)
{
    for (auto &c : list)
        upsert(c);
}

void ecs::entity::removePlayer(uint32_t id)
{
    players.erase(id);
}
void ecs::entity::removeEnemy(uint32_t id)
{

    try {
        if (onEnemyRemoved) onEnemyRemoved(id);
    } catch (...) {

    }
    enemies.erase(id);
}
void ecs::entity::removeProjectile(uint32_t id)
{
    projectiles.erase(id);
}
void ecs::entity::removeSprite(uint32_t id)
{
    sprites.erase(id);
}

ecs::components::Player *ecs::entity::getPlayer(uint32_t id)
{
    auto it = players.find(id);
    return it == players.end() ? nullptr : &it->second;
}

ecs::components::Enemy *ecs::entity::getEnemy(uint32_t id)
{
    auto it = enemies.find(id);
    return it == enemies.end() ? nullptr : &it->second;
}

ecs::components::Projectile *ecs::entity::getProjectile(uint32_t id)
{
    auto it = projectiles.find(id);
    return it == projectiles.end() ? nullptr : &it->second;
}

ecs::components::Sprite *ecs::entity::getSprite(uint32_t id)
{
    auto it = sprites.find(id);
    return it == sprites.end() ? nullptr : &it->second;
}

void ecs::entity::clear() {
    players.clear();
    enemies.clear();
    projectiles.clear();
    sprites.clear();
}


void ecs::entity::renderPlayers(SDL_Renderer *renderer, SDL_Texture *texture, int scale) const
{
    if (!renderer)
        return;

    const int baseSize = 32;
    int size = baseSize;
    if (scale > 0)
        size = baseSize * scale;

    for (const auto &kv : players) {
        const auto &p = kv.second;
        if (!p.alive)
            continue;


        if (!ecs::systems::shouldRenderBlinkingPlayer(p))
            continue;

        SDL_Rect dst{ static_cast<int>(p.posX), static_cast<int>(p.posY), size, size };

        if (texture) {
            SDL_RenderCopy(renderer, texture, nullptr, &dst);
            //I have to impleement rotation based on player direction
        } else {
            SDL_SetRenderDrawColor(renderer, 0, 200, 0, 255);
            SDL_RenderFillRect(renderer, &dst);
        }
    }
}

void ecs::entity::renderEnemies(SDL_Renderer *renderer, int scale) const
{
    if (!renderer)
        return;

    static std::unordered_map<int, SDL_Texture*> textureCache;
    
    static std::chrono::steady_clock::time_point lastAnimUpdate = std::chrono::steady_clock::now();
    static int enemy7AnimFrame = 0;
    
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastAnimUpdate).count();
    
    const int frameDelayMs = 100;
    const int totalFrames = 6;
    
    if (elapsed >= frameDelayMs) {
        enemy7AnimFrame = (enemy7AnimFrame + 1) % totalFrames;
        lastAnimUpdate = now;
    }
    
    const int baseSize = 48;
    int size = baseSize;
    if (scale > 0)
        size = baseSize * scale;

    for (const auto &kv : enemies) {
        const auto &e = kv.second;
        if (!e.alive)
            continue;
       /*  if (e.type == 7)
            size = baseSize * 2; */
        int enemyType = (e.type >= 1 && e.type <= 7) ? e.type : 1;
        SDL_Texture* texture = nullptr;
        
        auto it = textureCache.find(enemyType);
        if (it != textureCache.end()) {
            texture = it->second;
        } else {
            std::string filename = "enemy" + std::to_string(enemyType) + "-removebg-preview.png";
            std::string fullPath = "client/assets/Ennemis_Player/ennemis/" + filename;
            
            SDL_Surface* surf = IMG_Load(fullPath.c_str());
            if (surf) {
                texture = SDL_CreateTextureFromSurface(renderer, surf);
                SDL_FreeSurface(surf);
                textureCache[enemyType] = texture;
            }
        }
        
        int currentSize = (e.type == 6 || e.type == 7) ? size * 18 : size;
        if (e.type == 7)
            currentSize = currentSize * 2;
        
        if (texture) {
            SDL_Rect dst{ 
                static_cast<int>(e.posX - currentSize/2),
                static_cast<int>(e.posY - currentSize/2),
                currentSize, 
                currentSize 
            };
            
            if (e.type == 7) {
                const int frameWidth = 300;
                const int frameHeight = 420;
                
                SDL_Rect src{
                    enemy7AnimFrame * frameWidth,
                    0,
                    frameWidth,
                    frameHeight
                };
                
                SDL_RenderCopy(renderer, texture, &src, &dst);
            } else {
                SDL_RenderCopy(renderer, texture, nullptr, &dst);
            }
        } else {
            SDL_Rect dst{ static_cast<int>(e.posX), static_cast<int>(e.posY), currentSize, currentSize };
            SDL_SetRenderDrawColor(renderer, 200, 0, 0, 255);
            SDL_RenderFillRect(renderer, &dst);
        }
    }
}

static void drawLaser(SDL_Renderer *renderer, const ecs::components::Projectile &p)
{
    float dirX = p.velX, dirY = p.velY;
    float len = std::sqrt(dirX * dirX + dirY * dirY);
    float angle, step = 0.f;
    int beamW, beamH, segments = 0;

    if (len == 0.f) {
        dirX = 1.f;
        dirY = 0.f;
        len = 1.f;
    }
    dirX /= len;
    dirY /= len;
    angle = std::atan2(dirY, dirX) * 180.0f / 3.14159265f;
    beamW = static_cast<int>(p.beamLength);
    beamH = static_cast<int>(std::max<uint16_t>(2, p.hitRadius * 2));
    SDL_Rect dst{static_cast<int>(p.posX), static_cast<int>(p.posY - beamH / 2), beamW, beamH};
    SDL_SetRenderDrawColor(renderer, 80, 200, 255, 220);
    if (std::abs(angle) < 1e-2)
        SDL_RenderFillRect(renderer, &dst);
    else {
        segments = std::max(4, beamW / 16);
        step = p.beamLength / segments;
        for (int i = 0; i < segments; i++) {
            float cx = p.posX + dirX * (i * step);
            float cy = p.posY + dirY * (i * step);
            SDL_Rect seg{static_cast<int>(cx), static_cast<int>(cy - beamH / 2), static_cast<int>(step), beamH};
            SDL_RenderFillRect(renderer, &seg);
        }
    }
}

void ecs::entity::renderProjectiles(SDL_Renderer *renderer, int scale) const
{
    const int baseSize = 8;
    int size = baseSize;

    if (!renderer)
        return;
    if (scale > 0)
        size = baseSize * scale;
    for (const auto &kv : projectiles) {
        const auto &p = kv.second;

        if (!p.active)
            continue;
        if ((ecs::components::ProjectileType)p.type == ecs::components::ProjectileType::Laser) {
            drawLaser(renderer, p);
        } else {
            if (p.owner == 0)
                SDL_SetRenderDrawColor(renderer, 255, 230, 80, 255);
            else if (p.owner == 1)
                SDL_SetRenderDrawColor(renderer, 255, 60, 60, 255);
            else
                SDL_SetRenderDrawColor(renderer, 180, 180, 255, 255);
            SDL_Rect dst{ static_cast<int>(p.posX), static_cast<int>(p.posY), size, size };
            SDL_RenderFillRect(renderer, &dst);
        }
    }
}
