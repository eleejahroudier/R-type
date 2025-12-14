/**
 * @file playersis.cpp
 * @brief Player system utilities: movement and player-enemy collisions.
 * @details
 *  - Applies input flags to move the player while clamping to world bounds.
 *  - Checks circle-vs-circle collisions between players and enemies.
 * @note World bounds used here are [0, 1860] for X and [0, 1020] for Y.
 */

#include "player.system.hpp"
#include "../components/components.hpp"
#include "../blink.system.hpp"
#include <iostream>
#include <unordered_map>
#include <vector>

/**
 * @brief Move the player up by speed * dt, clamped to Y = 0.
 * @param p Player component to mutate.
 * @param speed Movement speed in pixels per second.
 * @param dt Delta time in seconds.
 * @note Position is stored as uint16_t; the float delta is truncated when applied.
 */
void moveUp(ecs::components::Player& p, float speed, float dt) {
    float delta = speed * dt;
    if (delta >= p.posY) p.posY = 0;
    else p.posY -= static_cast<uint16_t>(delta);
}

/**
 * @brief Move the player down by speed * dt, clamped to Y = 1020.
 * @param p Player component to mutate.
 * @param speed Movement speed in pixels per second.
 * @param dt Delta time in seconds.
 */
void moveDown(ecs::components::Player& p, float speed, float dt)
{
    float delta = speed * dt;
    if (delta + p.posY > 1020) p.posY = 1020;
    else p.posY += static_cast<uint16_t>(delta);
}

/**
 * @brief Move the player left by speed * dt, clamped to X = 0.
 * @param p Player component to mutate.
 * @param speed Movement speed in pixels per second.
 * @param dt Delta time in seconds.
 */
void moveLeft(ecs::components::Player& p, float speed, float dt) {
    float delta = speed * dt;
    if (delta >= p.posX) p.posX = 0;
    else p.posX -= static_cast<uint16_t>(delta);
}

/**
 * @brief Move the player right by speed * dt, clamped to X = 1860.
 * @param p Player component to mutate.
 * @param speed Movement speed in pixels per second.
 * @param dt Delta time in seconds.
 */
void moveRight(ecs::components::Player& p, float speed, float dt)
{
    float delta = speed * dt;
    if(delta + p.posX > 1860) p.posX = 1860;
    else p.posX += static_cast<uint16_t>(delta);
}

/**
 * @brief Apply input flags to move the player.
 * @param p Player component to mutate.
 * @param flags of input flags (INPUT_FORWARD, INPUT_BACKWARD, INPUT_LEFT, INPUT_RIGHT).
 * @param speed Movement speed in pixels per second.
 * @param dt Delta time in seconds.
 * @details Calls the appropriate directional movement helpers.
 */
void applyInputToPlayer(ecs::components::Player& p, uint8_t flags, float speed, float dt)
{
    if (flags & INPUT_FORWARD)  moveUp(p, speed, dt);
    if (flags & INPUT_BACKWARD) moveDown(p, speed, dt);
    if (flags & INPUT_LEFT)     moveLeft(p, speed, dt);
    if (flags & INPUT_RIGHT)    moveRight(p, speed, dt);
}

/**
 * @brief Check and resolve collisions between all players and enemies.
 * @param players Map of players keyed by entity ID.
 * @param enemies Map of enemies keyed by entity ID.
 * @details
 *  - Uses simple circle-vs-circle overlap with fixed radii.
 *  - On collision, the player is killed (health = 0, alive = false) and processing for that player stops.
 * @note Enemy state is not modified here.
 */
void checkPlayerEnemyCollisions(std::unordered_map<uint32_t, ecs::components::Player> &players, std::unordered_map<uint32_t, ecs::components::Enemy> &enemies)
{

    constexpr float ENEMY_COLLISION_RADIUS = 24.f;
    constexpr float CARRIER_COLLISION_RADIUS = 80.f;
    constexpr float PLAYER_COLLISION_RADIUS = 10.f;

    for (auto &pkv : players) {
        auto &player = pkv.second;
        if (!player.alive)
            continue;

        for (auto &ekv : enemies) {
            auto &enemy = ekv.second;
            if (!enemy.alive)
                continue;

            float dx = static_cast<float>(player.posX) - static_cast<float>(enemy.posX);
            float dy = static_cast<float>(player.posY) - static_cast<float>(enemy.posY);
            float distanceSquared = dx * dx + dy * dy;

            float enemyRadius = (enemy.type == 6) ? CARRIER_COLLISION_RADIUS : ENEMY_COLLISION_RADIUS;
            float combinedRadius = PLAYER_COLLISION_RADIUS + enemyRadius;
            float collisionDistanceSquared = combinedRadius * combinedRadius;

            if (distanceSquared <= collisionDistanceSquared) {
                if (ecs::systems::isPlayerInvincible(player)) {
                    continue;
                }
                constexpr uint8_t COLLISION_DAMAGE = 10;
                if (player.health > COLLISION_DAMAGE) {
                    player.health -= COLLISION_DAMAGE;
                } else {
                    player.health = 0;
                    player.alive = false;
                }
                
                ecs::systems::startPlayerBlink(player);
                
                break;
            }
        }
    }
}