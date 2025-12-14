/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Player Component header file
*/

#pragma once

namespace ecs::components {
     /**
     * @brief Player component describing a controllable character.
     */
    struct Player {
        /** Player display name. */
        std::string name;

        /** Unique entity identifier (authoritative from server). */
        uint32_t entityId = 0;

        /** Horizontal position in pixels (screen-space). */
        uint16_t posX = 0;
        /** Vertical position in pixels (screen-space). */
        uint16_t posY = 0;

        /** Current health points. */
        uint8_t health = 100;
        /** Current shield points. */
        uint8_t shield = 0;

        /** Player level. */
        uint8_t level = 1;
        /** Experience points. */
        uint16_t xp = 0;

        /** Current weapon index/type. */
        uint8_t weapon = 0;
        /** Time since last shot (seconds). */
        float fire_elapsed = 0.f;
        /** Shooting cooldown (seconds). */
        float fire_cd = 0.25f;

        /** Blink/invincibility system. */
        bool isBlinking = false;
        float blinkTimer = 0.f;
        float blinkDuration = 2.5f;

        /** Alive state flag. */
        bool alive = true;
    };
}