/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Enemy Component header file (server ECS)
*/

#pragma once

namespace ecs::components {

    /**
	 * @brief Enemy Component
	 */
    struct Enemy {

        //entity id
        uint32_t entityId = ecs::generateUniqueId();
        //enemy type
        uint8_t type = 0;
        //position to be updated
        uint16_t posX = 256;
        uint16_t posY = 0;
    
        //health
        uint8_t health = 100;
    
        //state
        bool alive = true;
        uint8_t state = 0;

        // wave movement 
        float originX = 0.f;
        float baseY = 0.f;
        float amplitude = 0.f;
        float frequency = 0.f;
        float phase = 0.f;
        float speed = 0.f;
        float elapsed = 0.f;

        /* Fire Shot (for Projectiles) */
        float fire_elapsed = 0.f;
        float fire_cd = 1.5f;
    };
}