/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Tue, Sep, 2025                                                     *
 * Title           - Mirro_Rtype                                                        *
 * Description     -                                                                    *
 *     enemy spawn functions                                                            *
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
constexpr uint8_t HEALTH_DRONE_WAVE = 24;
constexpr uint8_t HEALTH_DRONE_SNAKE = 32;
constexpr uint8_t HEALTH_TURRET = 60;
constexpr uint8_t HEALTH_TANK = 90;
constexpr uint8_t HEALTH_CARRIER = 255;
constexpr uint8_t HEALTH_BOSS = 1000;
constexpr uint8_t HEALTH_DEFAULT = 40;

uint8_t baseEnemyHealthFor(uint8_t type)
{
    switch (type) {
        case 2:
            return HEALTH_DRONE_WAVE;
        case 3:
            return HEALTH_DRONE_SNAKE;
        case 4:
            return HEALTH_TURRET;
        case 5:
            return HEALTH_TANK;
        case 6:
            return HEALTH_CARRIER;
        case 7:
            return HEALTH_BOSS;
        default:
            return HEALTH_DEFAULT;
    }
}
constexpr float SAFE_MARGIN = 48.f;
constexpr float MAX_COORD = 65535.f;
}

namespace ecs::systems {

void EnemySystem::spawnWave(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies)
{
    if (enemies.size() >= _config.maxConcurrent)
        return;

    const float spawnX = _config.worldWidth + _config.spawnPadding;
    const float baseCenterY = randomBaseY(_config.amplitude);

    const std::size_t count = std::max<std::size_t>(1, _config.enemiesPerWave);
    const float halfSpan = (static_cast<float>(count) - 1.f) * 0.5f;

    for (std::size_t i = 0; i < count; ++i) {
        ecs::components::Enemy enemy;
        enemy.entityId = ecs::generateUniqueId();
        enemy.type = 2;
        enemy.alive = true;
        enemy.state = static_cast<uint8_t>(_waveIndex % 255);
        enemy.health = baseEnemyHealthFor(enemy.type);

        enemy.originX = spawnX;
        enemy.speed = _config.horizontalSpeed;
        enemy.amplitude = _config.amplitude;
        enemy.frequency = _config.frequency;
        enemy.phase = static_cast<float>(i) * (2.f * PI / static_cast<float>(count));
        enemy.elapsed = 0.f;

        float offsetY = (static_cast<float>(i) - halfSpan) * _config.verticalSpacing;
        enemy.baseY = std::clamp(baseCenterY + offsetY,
                                 SAFE_MARGIN,
                                 _config.worldHeight - SAFE_MARGIN);

        enemy.posX = static_cast<uint16_t>(std::clamp(spawnX, 0.f, MAX_COORD));
        enemy.posY = static_cast<uint16_t>(std::clamp(enemy.baseY, 0.f, _config.worldHeight));

        enemies.emplace(enemy.entityId, enemy);
    }

    ++_waveIndex;
}

void EnemySystem::spawnWaveSnake(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies)
{
    if (enemies.size() >= _config.maxConcurrent)
        return;

    const float spawnX = _config.worldWidth + _config.spawnPadding;
    const float centerY = _config.worldHeight * 0.5f;

    const std::size_t count = std::max<std::size_t>(1, _config.enemiesPerWave);
    const float horizontalSpacing = 60.f;
    const float phaseSpacing = 0.8f;

    for (std::size_t i = 0; i < count; ++i) {
        ecs::components::Enemy enemy;
        enemy.entityId = ecs::generateUniqueId();
        enemy.type = 3;
        enemy.alive = true;
        enemy.state = static_cast<uint8_t>(_waveIndex % 255);
        enemy.health = baseEnemyHealthFor(enemy.type);

        enemy.originX = spawnX + (static_cast<float>(i) * horizontalSpacing);
        enemy.speed = _config.horizontalSpeed;
        enemy.amplitude = 60.f;
        enemy.frequency = _config.frequency;
        enemy.phase = static_cast<float>(i) * phaseSpacing;
        enemy.elapsed = 0.f;
        enemy.baseY = centerY;

        enemy.posX = static_cast<uint16_t>(std::clamp(enemy.originX, 0.f, MAX_COORD));
        enemy.posY = static_cast<uint16_t>(std::clamp(enemy.baseY, 0.f, _config.worldHeight));

        enemies.emplace(enemy.entityId, enemy);
    }

    ++_waveIndex;
}

void EnemySystem::spawnTurrets(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies)
{
    if (enemies.size() >= _config.maxConcurrent)
        return;

    std::uniform_int_distribution<int> posDist(0, 1);
    std::uniform_real_distribution<float> xDist(_config.worldWidth * 0.3f, _config.worldWidth * 0.8f);
    
    for (int i = 0; i < 2; ++i) {
        ecs::components::Enemy enemy;
        enemy.entityId = ecs::generateUniqueId();
        enemy.type = 4;
        enemy.alive = true;
        enemy.health = baseEnemyHealthFor(enemy.type);
        
        float x = xDist(_rng);
        float y = posDist(_rng) == 0 ? 100.f : _config.worldHeight - 100.f;
        
        enemy.originX = x;
        enemy.baseY = y;
        enemy.posX = static_cast<uint16_t>(x);
        enemy.posY = static_cast<uint16_t>(y);
        enemy.speed = 0.f;
        enemy.amplitude = 0.f;
        enemy.frequency = 0.f;
        enemy.elapsed = 0.f;
        
        enemies.emplace(enemy.entityId, enemy);
    }
    ++_waveIndex;
}

void EnemySystem::spawnTanks(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies)
{
    if (enemies.size() >= _config.maxConcurrent)
        return;

    const float spawnX = _config.worldWidth + _config.spawnPadding;
    std::uniform_real_distribution<float> yDist(SAFE_MARGIN * 2, _config.worldHeight - SAFE_MARGIN * 2);
    
    for (int i = 0; i < 2; ++i) {
        ecs::components::Enemy enemy;
        enemy.entityId = ecs::generateUniqueId();
        enemy.type = 5;
        enemy.alive = true;
        enemy.health = baseEnemyHealthFor(enemy.type);
        
        enemy.originX = spawnX;
        enemy.baseY = yDist(_rng);
        enemy.posX = static_cast<uint16_t>(spawnX);
        enemy.posY = static_cast<uint16_t>(enemy.baseY);
        enemy.speed = 30.f;
        enemy.amplitude = 20.f; 
        enemy.frequency = 0.3f;
        enemy.elapsed = 0.f;
        
        enemies.emplace(enemy.entityId, enemy);
    }
    ++_waveIndex;
}

void EnemySystem::spawnCarrier(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies)
{
    if (enemies.size() >= _config.maxConcurrent)
        return;

    const float spawnX = _config.worldWidth + _config.spawnPadding;
    
    std::uniform_int_distribution<int> posDist(0, 1);
    const float yPos = posDist(_rng) == 0 ? 150.f : _config.worldHeight - 150.f;
    
    ecs::components::Enemy enemy;
    enemy.entityId = ecs::generateUniqueId();
    enemy.type = 6;
    enemy.alive = true;
    enemy.health = baseEnemyHealthFor(enemy.type);
    
    enemy.originX = spawnX;
    enemy.baseY = yPos;
    enemy.posX = static_cast<uint16_t>(spawnX);
    enemy.posY = static_cast<uint16_t>(yPos);
    enemy.speed = 25.f;
    enemy.amplitude = 0.f;
    enemy.frequency = 0.f;
    enemy.elapsed = 0.f;
    enemy.fire_cd = 99999.f;
    
    enemies.emplace(enemy.entityId, enemy);
    ++_waveIndex;
}

void EnemySystem::spawnBoss(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies)
{
    if (enemies.size() >= _config.maxConcurrent)
        return;

    const float spawnX = _config.worldWidth + _config.spawnPadding;
    
    std::uniform_int_distribution<int> posDist(0, 1);
    const float yPos = _config.worldHeight * 0.5f + 200.0f;
    
    ecs::components::Enemy enemy;
    enemy.entityId = ecs::generateUniqueId();
    enemy.type = 7;
    enemy.alive = true;
    enemy.health = baseEnemyHealthFor(enemy.type);
    
    enemy.originX = spawnX;
    enemy.baseY = yPos;
    enemy.posX = static_cast<uint16_t>(spawnX);
    enemy.posY = static_cast<uint16_t>(yPos);
    enemy.speed = 0.f;
    enemy.amplitude = 0.f;
    enemy.frequency = 0.f;
    enemy.elapsed = 0.f;
    enemy.fire_cd = 2.f;
    
    enemies.emplace(enemy.entityId, enemy);
    ++_waveIndex;
}

void EnemySystem::spawnMagneticModule(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies)
{
}

void EnemySystem::spawnMovingWall(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies)
{
}

void EnemySystem::spawnCrusher(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies)
{
}

void EnemySystem::spawnRotatingLaser(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies)
{
}

}
