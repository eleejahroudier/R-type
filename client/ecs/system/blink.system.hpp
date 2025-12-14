/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Player blink system header file (client ECS)
*/

#pragma once

#include "../components/components.hpp"
#include <unordered_map>

namespace ecs::systems {
    
    /**
     * @brief Update blink timers for all players and manage blink state.
     * @param players Map of players keyed by entity ID.
     * @param dt Delta time in seconds.
     * @details Decrements blink timer and disables blinking when timer expires.
     */
    void updatePlayerBlink(std::unordered_map<uint32_t, ecs::components::Player> &players, float dt);

    /**
     * @brief Check if a player should be rendered during blink effect.
     * @param player Player component to check.
     * @return true if player should be visible, false if blinking (invisible frame).
     */
    bool shouldRenderBlinkingPlayer(const ecs::components::Player &player);
}