#include "projectile.system.hpp"
#include <algorithm>
#include <limits>
#include <cmath>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#undef min
#undef max
#endif

namespace {

uint8_t enemyProjectileDamage(uint8_t enemyType)
{
    switch (enemyType) {
        case 4:
            return 18;
        case 5:
            return 24;
        default:
            return 12;
    }
}

uint16_t enemyProjectileRadius(uint8_t enemyType)
{
    switch (enemyType) {
        case 4:
            return 10;
        case 5:
            return 10;
        default:
            return 10;
    }
}

}

void ecs::systems::projectile::updateProjectiles(std::vector<ecs::components::Projectile> &projectiles, float dt)
{
    for (auto &p : projectiles) {
        if (!p.active)
            continue;
        
        p.lifetime += dt;
        if (p.lifetime >= p.maxLifetime) {
            p.active = false;
            continue;
        }
        
        p.posX += p.velX * dt;
        p.posY += p.velY * dt;
        
        if (p.posX < -100 || p.posX > 2500 || p.posY < -100 || p.posY > 1500) {
            p.active = false;
            continue;
        }
    }
    
    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(), [](auto &p) {
            return !p.active;
        }), 
        projectiles.end()
    );
}

void ecs::systems::projectile::enemyAutoFire(
    std::vector<ecs::components::Projectile> &projectiles, 
    std::unordered_map<uint32_t, ecs::components::Enemy> &enemies,
    std::unordered_map<uint32_t, ecs::components::Player> &players,
    float dt)
{
    if (enemies.empty() || players.empty()) 
        return;

    int projectilesSpawnedThisFrame = 0;
    const int MAX_ENEMY_PROJECTILES_PER_FRAME = 3;

    for (auto &[enemyId, enemy] : enemies) {
        if (!enemy.alive)
            continue;

        if (projectiles.size() >= 80) {
            break;
        }

        if (projectilesSpawnedThisFrame >= MAX_ENEMY_PROJECTILES_PER_FRAME) {
            break;
        }

        enemy.fire_elapsed += dt;
        if (enemy.fire_elapsed < enemy.fire_cd)
            continue;

        enemy.fire_elapsed = 0.f;

        const uint8_t projectileDamage = enemyProjectileDamage(enemy.type);
        const uint16_t projectileRadius = enemyProjectileRadius(enemy.type);

        if (enemy.type == 4 || enemy.type == 7) {
            ecs::components::Player* closestPlayer = nullptr;
            float minDistSq = std::numeric_limits<float>::max();

            for (auto &[playerId, player] : players) {
                if (!player.alive)
                    continue;

                float dx = static_cast<float>(player.posX) - static_cast<float>(enemy.posX);
                float dy = static_cast<float>(player.posY) - static_cast<float>(enemy.posY);
                float distSq = dx * dx + dy * dy;

                if (distSq < minDistSq) {
                    minDistSq = distSq;
                    closestPlayer = &player;
                }
            }

            if (closestPlayer) {
                float dx = static_cast<float>(closestPlayer->posX) - static_cast<float>(enemy.posX);
                float dy = static_cast<float>(closestPlayer->posY) - static_cast<float>(enemy.posY);
                float dist = std::sqrt(dx * dx + dy * dy);

                if (dist > 0.f) {
                    float speed = 220.f;
                    float velX = (dx / dist) * speed;
                    float velY = (dy / dist) * speed;

                    spawnSimpleProjectile(projectiles, 1, 
                        static_cast<float>(enemy.posX), 
                        static_cast<float>(enemy.posY), 
                        velX, velY, 
                        projectileDamage, projectileRadius, 4.f, 1, enemy.entityId);
                    
                    if (!projectiles.empty()) {
                        projectiles.back().type = enemy.type;
                    }
                    
                    projectilesSpawnedThisFrame++;
                }
            }
        } else {
            spawnSimpleProjectile(projectiles, 1, 
                static_cast<float>(enemy.posX) - 16.f, 
                static_cast<float>(enemy.posY) + 12.f, 
                -350.f, 0.f, 
                projectileDamage, projectileRadius, 4.f, 1, enemy.entityId);
            
            if (!projectiles.empty()) {
                projectiles.back().type = enemy.type;
            }
            
            projectilesSpawnedThisFrame++;
        }
    }
}

void ecs::systems::projectile::spawnSimpleProjectile(
    std::vector<ecs::components::Projectile> &projectiles,
    uint8_t owner,
    float posX, float posY,
    float velX, float velY,
    uint8_t damage,
    uint16_t hitRadius,
    float maxLifetime,
    int16_t pierceCount,
    uint32_t shooterId)
{
    if (projectiles.size() >= 100) {
        std::cerr << "[WARNING] Max projectiles reached, cannot spawn more!" << std::endl;
        return;
    }

    ecs::components::Projectile proj;
    proj.type = static_cast<uint8_t>(ecs::components::ProjectileType::Simple);
    proj.owner = owner;
    proj.shooterId = shooterId;
    proj.posX = posX;
    proj.posY = posY;
    proj.velX = velX;
    proj.velY = velY;
    proj.damage = damage;
    proj.hitRadius = hitRadius;
    proj.maxLifetime = maxLifetime;
    proj.lifetime = 0.f;
    proj.pierceCount = pierceCount;
    proj.active = true;
    projectiles.push_back(proj);
}

void ecs::systems::projectile::spawnLaser(
    std::vector<ecs::components::Projectile> &projectiles,
    uint8_t owner,
    float posX, float posY,
    float dirX, float dirY,
    float length,
    uint8_t damage,
    uint16_t beamHalfWidth,
    float maxLifetime,
    uint32_t shooterId)
{
    if (projectiles.size() >= 100) {
        std::cerr << "[WARNING] Max projectiles reached, cannot spawn laser!" << std::endl;
        return;
    }

    float nx = dirX, ny = dirY;
    float nlen = std::sqrt(nx*nx + ny*ny);
    
    if (nlen == 0.f) {
        nx = 1.f;
        ny = 0.f;
    } else {
        nx /= nlen;
        ny /= nlen;
    }
    
    ecs::components::Projectile proj;
    proj.type = static_cast<uint8_t>(ecs::components::ProjectileType::Laser);
    proj.owner = owner;
    proj.shooterId = shooterId;
    proj.posX = posX;
    proj.posY = posY;
    proj.velX = nx;
    proj.velY = ny;
    proj.beamLength = length;
    proj.damage = damage;
    proj.hitRadius = beamHalfWidth;
    proj.maxLifetime = maxLifetime;
    proj.lifetime = 0.f;
    proj.pierceCount = -1;
    proj.active = true;
    projectiles.push_back(proj);
}