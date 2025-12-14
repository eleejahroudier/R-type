/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Player Component header file (server ECS)
*/

#pragma once

namespace ecs::components {
    /**
	 * @brief PLAYER COMPONENT
	 */
    struct Player {

        // Player_name
        std::string name;

        // entity id
        uint32_t entityId = ecs::generateUniqueId();
        // Position
        uint16_t posX = 0;
        uint16_t posY = 0;

        // LIFE
        uint8_t health = 100;
        uint8_t shield = 0;

        // LVL
        uint8_t level = 1;
        uint16_t xp = 0;

        //  WEAPON
        float fire_elapsed = 0.f;
        float fire_cd = 0.25f;
        uint8_t weapon = 0;

        // Special fire (separate timer)
        float special_elapsed = 0.f;
        float special_cd = 0.6f;

        // Blink/invincibility system
        bool isBlinking = false;
        float blinkTimer = 0.f;
        float blinkDuration = 2.5f;

        bool alive = true;
    };

}