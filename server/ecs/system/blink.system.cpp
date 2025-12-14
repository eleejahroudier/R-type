/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Player blink system implementation (server ECS)
*/

#include "blink.system.hpp"
#include <iostream>

void ecs::systems::updatePlayerBlink(std::unordered_map<uint32_t, ecs::components::Player> &players, float dt)
{
    for (auto &[playerId, player] : players) {
        if (!player.alive || !player.isBlinking)
            continue;

        player.blinkTimer -= dt;
        
        if (player.blinkTimer <= 0.0f) {
            player.isBlinking = false;
            player.blinkTimer = 0.0f;
            std::cout << "[SERVER][BLINK] Player " << playerId << " blink ended." << std::endl;
        }
    }
}

void ecs::systems::startPlayerBlink(ecs::components::Player &player)
{
    player.isBlinking = true;
    player.blinkTimer = player.blinkDuration;
    std::cout << "[SERVER][BLINK] Player blink started for " << player.blinkDuration << " seconds." << std::endl;
}

bool ecs::systems::isPlayerInvincible(const ecs::components::Player &player)
{
    return player.alive && player.isBlinking;
}