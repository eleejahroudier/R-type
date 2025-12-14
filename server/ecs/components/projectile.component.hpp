/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Projectiles Component header file
*/

#pragma once

#include <cstdint>
#include "../entities/entities.hpp"

namespace ecs::components {
    /**
	 * @brief Type of projectile used in-game.
	 */
    enum class ProjectileType : uint8_t {
        Simple = 0,
        Laser = 1,
    };

    /**
	 * @brief PROJECTILE COMPONENT
	 */
    struct Projectile {
        /* Entity ID */
        uint32_t entityId = ecs::generateUniqueId();

        /* Weapon Type stored as underlying byte (see ProjectileType) */
        uint8_t type = static_cast<uint8_t>(ProjectileType::Simple);

        /* Owner (0 = player, 1 = enemy, 2 = neutral) */
        uint8_t owner = 0;

        /* Player ID (client id) who fired it, 0 if none */
        uint32_t shooterId = 0;

        /* projectile position */
        float posX = 0.f;
        float posY = 0.f;

        /* projectile velocity */
        float velX = 0.f;
        float velY = 0.f;

        /* Laser beam length (only used when type == ProjectileType::Laser) */
        float beamLength = 0.f;

        /* projectile damage */
        uint8_t damage = 10;

        /* projectile hit radius (or half-width for lasers) */
        uint16_t hitRadius = 8;

        /* projectile lifetime */
        float lifetime = 0.f;
        float maxLifetime = 3.f;
        int16_t pierceCount = 1;

        /* projectile state */
        bool active = true;
    };
};
