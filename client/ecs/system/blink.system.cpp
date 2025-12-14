/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Player blink system implementation (client ECS)
*/

#include "blink.system.hpp"
#include <cmath>

void ecs::systems::updatePlayerBlink(std::unordered_map<uint32_t, ecs::components::Player> &players, float dt)
{
    for (auto &[playerId, player] : players) {
        if (!player.alive || !player.isBlinking)
            continue;

        player.blinkTimer -= dt;
        
        if (player.blinkTimer <= 0.0f) {
            player.isBlinking = false;
            player.blinkTimer = 0.0f;
        }
    }
}

bool ecs::systems::shouldRenderBlinkingPlayer(const ecs::components::Player &player)
{
    if (!player.isBlinking)
        return true;
    
    float timeElapsed = player.blinkDuration - player.blinkTimer;
    int blinkPhase = static_cast<int>(timeElapsed / 0.1f);
    return (blinkPhase % 2) == 0;
}