/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Player blink system header file (server ECS)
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
     * @brief Start the blink effect for a player after taking damage.
     * @param player Player component to modify.
     * @details Sets isBlinking to true and resets the blink timer.
     */
    void startPlayerBlink(ecs::components::Player &player);

    /**
     * @brief Check if a player is currently invincible due to blinking.
     * @param player Player component to check.
     * @return true if player is invincible, false otherwise.
     */
    bool isPlayerInvincible(const ecs::components::Player &player);
}