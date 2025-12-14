/**
 * @file projectile.system.hpp
 * @brief Projectiles system: handle player or ennemies projectiles. 
 *
 * Ce fichier contient uniquement les déclarations et la documentation
 * associée à la classe Client. Les définitions seront dans `network.cpp`.
 */

#pragma once

#include <iostream>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <vector>
#include <unordered_map>
#include "../components/components.hpp"
#include "../../src/inputshandling/inputs_checking.hpp"

namespace ecs::systems::projectile {
    /**
     * @brief Update all projectiles every ticks.
     * @param projectiles Vector of Projectile components.
     * @param dt delta time (tick).
     */
    void updateProjectiles(std::vector<ecs::components::Projectile> &projectiles, float dt);

    /**
     * @brief Spawn a simple projectile with arbitrary direction and tuning.
     * @param owner 0=player,1=enemy,2=neutral
     * @param posX,posY starting position
     * @param velX,velY velocity components
     * @param damage damage value
     * @param hitRadius collision radius
     * @param maxLifetime seconds before despawn
     * @param pierceCount number of entities it can pierce before despawn (<=0 means infinite)
     */
    void spawnSimpleProjectile(std::vector<ecs::components::Projectile> &projectiles,
                               uint8_t owner,
                               float posX, float posY,
                               float velX, float velY,
                               uint8_t damage = 10,
                               uint16_t hitRadius = 8,
                               float maxLifetime = 3.f,
                               int16_t pierceCount = 1,
                               uint32_t shooterId = 0);

    /**
     * @brief Spawn a laser projectile (beam) from a position with a direction.
     * The beam is represented by a segment starting at (posX,posY) and extending
     * along the normalized direction (dirX,dirY) with given length.
     * @param beamHalfWidth Half width used for collision (uses hitRadius field)
     * @param maxLifetime Laser life time
     */
    void spawnLaser(std::vector<ecs::components::Projectile> &projectiles,
                    uint8_t owner,
                    float posX, float posY,
                    float dirX, float dirY,
                    float length,
                    uint8_t damage = 15,
                    uint16_t beamHalfWidth = 4,
                    float maxLifetime = 0.2f,
                    uint32_t shooterId = 0);

    /**
     * @brief Check if a player projectile collide an enemy.
     * @param projectiles Vector of Projectiles component.
     * @param enemies Unordered map of ennemies component.
     * @param players Unordered map of players component.
     */
    void checkProjectileEnemyCollisions(std::vector<ecs::components::Projectile> &projectiles, std::unordered_map<uint32_t, ecs::components::Enemy> &enemies, std::unordered_map<uint32_t, ecs::components::Player> &players);

    /**
     * @brief Check if an enemy projectile collides with a player.
     * @param projectiles Vector of Projectiles component.
     * @param players Unordered map of players component.
     */
    void checkEnemyProjectilePlayerCollisions(std::vector<ecs::components::Projectile> &projectiles, std::unordered_map<uint32_t, ecs::components::Player> &players);

    /**
     * @brief Apply player projectile handler on <SHOOT> input.
     * @param projectiles Vector of Projectiles component.
     * @param player Player component
     * @param flags Input flags.
     * @param dt delta time (tick)
     */
    void applyPlayerProjectileInputs(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId, uint8_t flags, float dt);

    /**
     * @brief Apply enemy projectiles handler on cooldown.
     * @param projectiles Vector of projectiles component.
     * @param enemies Unordered map of enemies component.
     * @param dt delta time (tick)
     */
    void enemyAutoFire(
        std::vector<ecs::components::Projectile> &projectiles, 
        std::unordered_map<uint32_t, ecs::components::Enemy> &enemies,
        std::unordered_map<uint32_t, ecs::components::Player> &players,
        float dt);
}
