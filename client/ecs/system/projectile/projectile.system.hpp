/**
 * @file projectile.system.hpp
 * @brief Projectile spawning, update logic, and sprite utility functions.
 */

#pragma once

#include "../components/components.hpp"
#include "../entity/registry.hpp"
#include <chrono>

namespace ecs::systems {
    /**
     * @brief Spawn a projectile component with initial kinematics and metadata.
     * @param reg Registry to mutate.
     * @param entityId Unique entity identifier for this projectile.
     * @param type Projectile type (weapon/pattern id).
     * @param owner Owner category (0=player,1=enemy,2=neutral).
     * @param x Initial X position (pixels).
     * @param y Initial Y position (pixels).
     * @param vx Initial X velocity (pixels per second).
     * @param vy Initial Y velocity (pixels per second).
     * @param damage Damage per hit (default 10).
     * @param hitRadius Collision radius in pixels (default 8).
     * @param maxLifetime Maximum lifetime in seconds (default 3.f).
     * @param pierce Piercing capacity (default 1; -1 for infinite).
     */
    void spawnProjectile(
        ecs::entity &reg,
        std::uint32_t entityId,
        std::uint8_t type,
        std::uint8_t owner,
        float x,
        float y,
        float vx,
        float vy,
        std::uint8_t damage = 10,
        std::uint16_t hitRadius = 8,
        float maxLifetime = 3.f,
        int16_t pierce = 1);

    /**
     * @brief Update all active projectiles (integration, lifetime, culling).
     * @param reg Registry containing projectiles to update.
     * @param dt Delta time (seconds) since last update.
     */
    void updateProjectiles(ecs::entity &reg, float dt);
    
    /**
     * @brief Ensure a Sprite component exists for a projectile with an optional texture.
     * @param reg Registry to mutate.
     * @param entityId Projectile entity ID.
     * @param projectileType Type of projectile (determines missile sprite).
     * @param spritePath Optional explicit texture path for the projectile.
     */
    void createProjectileSprite(
        ecs::entity &reg,
        std::uint32_t entityId,
        std::uint8_t projectileType,
        const std::string &spritePath = "");
}
