/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Projectiles Component header file (client)
*/

#pragma once

namespace ecs::components {
    /**
     * @brief Projectiles types
     */
    enum class ProjectileType : uint8_t {
        Simple = 0,
        Laser = 1,
    };

    /**
     * @brief Projectile component for bullets, missiles, etc.
     */
    struct Projectile {
        /** Unique entity identifier (client-generated if needed). */
        uint32_t entityId = 0;

        /** Projectile type (weapon/pattern identifier). */
        uint8_t type = 0;

        /** Owner (0=player, 1=enemy, 2=neutral). */
        uint8_t owner = 0;

        /** Player/client id who fired this projectile (server authority). */
        uint32_t shooterId = 0;

        /** Horizontal position (pixels). */
        float posX = 0.f;
        /** Vertical position (pixels). */
        float posY = 0.f;

        /** Horizontal velocity (pixels per second). */
        float velX = 0.f;
        /** Vertical velocity (pixels per second). */
        float velY = 0.f;

        /** Damage per hit. */
        uint8_t damage = 10;

    /** For lasers: beam segment length in pixels. */
    float beamLength = 0.f;

    /** Collision hit radius (pixels). */
        uint16_t hitRadius = 8;

        /** Current lifetime (seconds). */
        float lifetime = 0.f;
        /** Maximum lifetime (seconds) before deactivation). */
        float maxLifetime = 3.f;
        /**
         * Piercing capacity (remaining entities it can hit):
         *  1  = consumed on first hit (classic)
         * >1  = decremented per hit until 0 => inactive
         * -1  = infinite piercing
         */
        int16_t pierceCount = 1;

        /** Active flag (false when expired or consumed). */
        bool active = true;
    };
}
