/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Projectile collisions system functions (server ECS)
*/

#include "projectile.system.hpp"
#include "../blink.system.hpp"
#include <algorithm>
#include <cmath>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#undef min
#undef max
#endif

static bool testCircleCircle(float x1, float y1, float r1, float x2, float y2, float r2)
{
    float dx = x1 - x2;
    float dy = y1 - y2;
    float r = r1 + r2;
    return (dx*dx + dy*dy) <= (r*r);
}

static bool testSegmentCircle(float sx, float sy, float dirX, float dirY, float segLen, float cx, float cy, float radius)
{
    if (dirX == 0.f && dirY == 0.f)
        dirX = 1.f;
    
    float len = std::sqrt(dirX*dirX + dirY*dirY);
    if (len > 0.f) {
        dirX /= len;
        dirY /= len;
    }
    
    float t = ((cx - sx) * dirX + (cy - sy) * dirY);
    t = std::max(0.f, std::min(segLen, t));
    
    float px = sx + dirX * t;
    float py = sy + dirY * t;
    float dx = cx - px;
    float dy = cy - py;
    
    return (dx*dx + dy*dy) <= (radius*radius);
}

static inline bool isLaser(const ecs::components::Projectile &p)
{
    return static_cast<ecs::components::ProjectileType>(p.type) == ecs::components::ProjectileType::Laser;
}

static bool projectileHitsEnemy(const ecs::components::Projectile &p, const ecs::components::Enemy &enemy)
{
    constexpr float ENEMY_COLLISION_RADIUS = 24.f;
    constexpr float BOSS_COLLISION_RADIUS = 120.f;
    

    const float enemyRadius = (enemy.type == 7) ? BOSS_COLLISION_RADIUS : ENEMY_COLLISION_RADIUS;
    
    if (isLaser(p)) {
        return testSegmentCircle(
            p.posX, p.posY,
            p.velX, p.velY,
            p.beamLength,
            static_cast<float>(enemy.posX), static_cast<float>(enemy.posY),
            p.hitRadius + enemyRadius);
    }
    return testCircleCircle(
        p.posX, p.posY, static_cast<float>(p.hitRadius),
        static_cast<float>(enemy.posX), static_cast<float>(enemy.posY),
        enemyRadius);
}

static bool projectileHitsPlayer(const ecs::components::Projectile &p, const ecs::components::Player &player)
{
    constexpr float PLAYER_COLLISION_RADIUS = 10.f;
    if (isLaser(p)) {
        return testSegmentCircle(
            p.posX, p.posY,
            p.velX, p.velY,
            p.beamLength,
            static_cast<float>(player.posX), static_cast<float>(player.posY),
            p.hitRadius + PLAYER_COLLISION_RADIUS);
    }
    return testCircleCircle(
        p.posX, p.posY, static_cast<float>(p.hitRadius),
        static_cast<float>(player.posX), static_cast<float>(player.posY),
        PLAYER_COLLISION_RADIUS);
}

static void grantXpToShooter(std::unordered_map<uint32_t, ecs::components::Player> &players, uint32_t shooterId)
{
    auto it = players.find(shooterId);
    if (it == players.end())
        return;
    
    auto &player = it->second;
    player.xp = static_cast<uint16_t>(player.xp + 1);
    
    if (player.xp >= 20) {
        player.level = static_cast<uint8_t>(player.level + 1);
        player.xp = static_cast<uint16_t>(player.xp - 20);
    }
}

static void consumeProjectileOnHit(ecs::components::Projectile &projectile)
{
    if (isLaser(projectile))
        return;
    
    if (projectile.pierceCount > 0) {
        projectile.pierceCount -= 1;
        if (projectile.pierceCount == 0)
            projectile.active = false;
    } else if (projectile.pierceCount == 0) {
        projectile.active = false;
    }
}

static void applyDamageToPlayer(const ecs::components::Projectile &projectile, uint32_t pid, ecs::components::Player &player)
{
    if (ecs::systems::isPlayerInvincible(player)) {
        return;
    }

    uint8_t damage = projectile.damage;
    
    if (player.shield > 0 && damage > 0) {
        const uint8_t absorbed = std::min(player.shield, damage);
        player.shield = static_cast<uint8_t>(player.shield - absorbed);
        damage = static_cast<uint8_t>(damage - absorbed);
    }

    if (damage == 0)
        return;

    if (player.health <= damage) {
        player.health = 0;
        player.alive = false;
        std::cout << "[SERVER][HIT] Player " << pid << " died." << std::endl;
    } else {
        player.health = static_cast<uint8_t>(player.health - damage);
        ecs::systems::startPlayerBlink(player);
    }
}

static void applyDamageToEnemy(const ecs::components::Projectile &projectile, ecs::components::Enemy &enemy)
{
    const uint8_t damage = projectile.damage;

    if (enemy.health <= damage) {
        enemy.health = 0;
        enemy.alive = false;
    } else {
        enemy.health = static_cast<uint8_t>(enemy.health - damage);
    }
}

void ecs::systems::projectile::checkProjectileEnemyCollisions(
    std::vector<ecs::components::Projectile> &projectiles,
    std::unordered_map<uint32_t, ecs::components::Enemy> &enemies,
    std::unordered_map<uint32_t, ecs::components::Player> &players)
{
    for (size_t i = 0; i < projectiles.size(); ++i) {
        auto &projectile = projectiles[i];
        
        if (!projectile.active || projectile.owner != 0)
            continue;
        
        bool hitSomething = false;
        
        for (auto &[enemyId, enemy] : enemies) {
            if (!enemy.alive)
                continue;
            
            if (!projectileHitsEnemy(projectile, enemy))
                continue;
            
            applyDamageToEnemy(projectile, enemy);
            
            if (!enemy.alive) {
                grantXpToShooter(players, projectile.shooterId);
            }
            
            consumeProjectileOnHit(projectile);
            hitSomething = true;
            break;
        }
        if (!projectile.active)
            continue;
    }
}

void ecs::systems::projectile::checkEnemyProjectilePlayerCollisions(
    std::vector<ecs::components::Projectile> &projectiles,
    std::unordered_map<uint32_t, ecs::components::Player> &players)
{
    for (size_t i = 0; i < projectiles.size(); ++i) {
        auto &projectile = projectiles[i];
        
        if (!projectile.active || projectile.owner != 1)
            continue;
        
        for (auto &[pid, player] : players) {
            if (!player.alive)
                continue;
            
            if (!projectileHitsPlayer(projectile, player))
                continue;
            
            applyDamageToPlayer(projectile, pid, player);
            consumeProjectileOnHit(projectile);
            break;
        }
        
        if (!projectile.active)
            continue;
    }
}
