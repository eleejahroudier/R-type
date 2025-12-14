/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Tue, Sep, 2025                                                     *
 * Title           - Mirro_Rtype                                                        *
 * Description     -                                                                    *
 *     enemy update functions                                                           *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ *
 *                                                                                      *
 *       ▄▀▀█▄▄▄▄  ▄▀▀▄▀▀▀▄  ▄▀▀█▀▄    ▄▀▀▀█▀▀▄  ▄▀▀█▄▄▄▄  ▄▀▄▄▄▄   ▄▀▀▄ ▄▄             *
 *      ▐  ▄▀   ▐ █   █   █ █   █  █  █    █  ▐ ▐  ▄▀   ▐ █ █    ▌ █  █   ▄▀            *
 *        █▄▄▄▄▄  ▐  █▀▀▀▀  ▐   █  ▐  ▐   █       █▄▄▄▄▄  ▐ █      ▐  █▄▄▄█             *
 *        █    ▌     █          █        █        █    ▌    █         █   █             *
 *       ▄▀▄▄▄▄    ▄▀        ▄▀▀▀▀▀▄   ▄▀        ▄▀▄▄▄▄    ▄▀▄▄▄▄▀   ▄▀  ▄▀             *
 *       █    ▐   █         █       █ █          █    ▐   █     ▐   █   █               *
 *       ▐        ▐         ▐       ▐ ▐          ▐        ▐         ▐   ▐               *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ */

#include "enemy.system.hpp"
#include <algorithm>
#include <cmath>

namespace {
constexpr float PI = 3.14159265358979323846f;
constexpr float MAX_COORD = 65535.f;
}

namespace ecs::systems {

void EnemySystem::updateDroneWave(ecs::components::Enemy& enemy, float dt)
{
    float x = enemy.originX - enemy.speed * enemy.elapsed;
    float angle = 2.f * PI * enemy.frequency * enemy.elapsed + enemy.phase;
    float y = enemy.baseY + enemy.amplitude * std::sin(angle);

    enemy.posX = static_cast<uint16_t>(std::clamp(x, 0.f, MAX_COORD));
    enemy.posY = static_cast<uint16_t>(std::clamp(y, 0.f, _config.worldHeight));
}

void EnemySystem::updateDroneSnake(ecs::components::Enemy& enemy, float dt)
{
    updateDroneWave(enemy, dt);
}

void EnemySystem::updateTurret(ecs::components::Enemy& enemy, float dt)
{
    // Tourelle fixe - pas de mouvement
    // La logique de tir sera dans le système de projectiles
}

void EnemySystem::updateTank(ecs::components::Enemy& enemy, float dt)
{
    float x = enemy.originX - enemy.speed * enemy.elapsed;
    float angle = 2.f * PI * enemy.frequency * enemy.elapsed;
    float y = enemy.baseY + enemy.amplitude * std::sin(angle);

    enemy.posX = static_cast<uint16_t>(std::clamp(x, 0.f, MAX_COORD));
    enemy.posY = static_cast<uint16_t>(std::clamp(y, 0.f, _config.worldHeight));
}

void EnemySystem::updateCarrier(ecs::components::Enemy& enemy, float dt, 
                                std::unordered_map<uint32_t, ecs::components::Enemy>& enemies)
{

    float x = enemy.originX - enemy.speed * enemy.elapsed;
    
    enemy.posX = static_cast<uint16_t>(std::clamp(x, 0.f, MAX_COORD));
    enemy.posY = static_cast<uint16_t>(std::clamp(enemy.baseY, 0.f, _config.worldHeight));
}

void EnemySystem::updateMagneticModule(ecs::components::Enemy& enemy, float dt)
{
}

void EnemySystem::updateMovingWall(ecs::components::Enemy& enemy, float dt)
{
}

void EnemySystem::updateCrusher(ecs::components::Enemy& enemy, float dt)
{
}

void EnemySystem::updateRotatingLaser(ecs::components::Enemy& enemy, float dt)
{
}

}
