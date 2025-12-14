/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Tue, Sep, 2025                                                     *
 * Title           - Mirro_Rtype                                                        *
 * Description     -                                                                    *
 *     enemy system main functions                                                      *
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

/**
 * @file enemy.system.cpp
 * @brief Enemy system main implementation with R-Type enemy types.
 * @details
 *  Types:
 *   2: Drone basique (vague sinusoïdale)
 *   3: Drone snake (formation serpent)
 *   4: Tourelle fixe (attachée au sol/mur)
 *   5: Tourelle mobile/Tank (déplacement lent)
 *   6: Drone porteur (spawn d'autres ennemis)
 *   7: Module magnétique (attraction/répulsion)
 *   8: Obstacle mécanique (mur mobile)
 *   9: Bloc écraseur (mouvement vertical)
 *   10: Laser rotatif (rotation autour d'un point)
 */

#include "enemy.system.hpp"
#include <algorithm>
#include <iostream>

namespace {
constexpr float SAFE_MARGIN = 48.f;
}

namespace ecs::systems {

EnemySystem::EnemySystem()
    : _config()
    , _spawnTimer(_config.spawnInterval)
    , _waveIndex(0)
    , _rng(std::random_device{}())
{
}

void EnemySystem::setConfig(const EnemyWaveConfig& cfg)
{
    _config = cfg;
    _spawnTimer = std::min(_spawnTimer, _config.spawnInterval);
}

void EnemySystem::reset()
{
    _spawnTimer = _config.spawnInterval;
    _waveIndex = 0;
}

void EnemySystem::setDifficultyLevel(uint8_t level)
{
    _difficultyLevel = std::clamp<uint8_t>(level, 1, 10);
    

    _config.spawnInterval = 8.0f - ((_difficultyLevel - 1) * 0.6f);
    _config.spawnInterval = std::max(2.5f, _config.spawnInterval);
    

    _config.enemiesPerWave = 3 + (_difficultyLevel - 1);
    

    _config.horizontalSpeed = 80.0f + ((_difficultyLevel - 1) * 12.0f);
    

    _config.maxConcurrent = 20;
    
}

void EnemySystem::update(float dt, std::unordered_map<uint32_t, ecs::components::Enemy>& enemies)
{
    if (dt <= 0.f)
        return;

    if (_difficultyLevel != _lastDifficultyLevel) {
        enemies.clear();
        if (_onLevelChange) {
            _onLevelChange();
        }
        spawnBoss(enemies);
        _lastDifficultyLevel = _difficultyLevel;
        return;
    }

    _spawnTimer += dt;
    if (_spawnTimer >= _config.spawnInterval) {
        _spawnTimer -= _config.spawnInterval;
        
        std::uniform_int_distribution<int> chanceDist(0, 99);

        int waveChance = 60 + (_difficultyLevel * 3);
        int snakeChance = 30 + (_difficultyLevel * 4);
        int turretChance = 20 + (_difficultyLevel * 6);
        int tankChance = 15 + (_difficultyLevel * 5);
        int carrierChance = 5 + (_difficultyLevel * 2);

        if (chanceDist(_rng) < waveChance) {
            spawnWave(enemies);
        }

        if (chanceDist(_rng) < snakeChance) {
            spawnWaveSnake(enemies);
        }

        if (chanceDist(_rng) < turretChance) {
            spawnTurrets(enemies);
        }

        if (chanceDist(_rng) < tankChance) {
            spawnTanks(enemies);
        }

        if (chanceDist(_rng) < carrierChance) {
            spawnCarrier(enemies);
        }
    }

    for (auto it = enemies.begin(); it != enemies.end();) {
        auto &enemy = it->second;
        if (!enemy.alive) {
            it = enemies.erase(it);
            continue;
        }

        enemy.elapsed += dt;
        
        switch(enemy.type) {
            case 2: updateDroneWave(enemy, dt); break;
            case 3: updateDroneSnake(enemy, dt); break;
            case 4: updateTurret(enemy, dt); break;
            case 5: updateTank(enemy, dt); break;
            case 6: updateCarrier(enemy, dt, enemies); break;
        }

        float x = static_cast<float>(enemy.posX);
        float y = static_cast<float>(enemy.posY);
        
        if (x < -_config.spawnPadding || 
            x > _config.worldWidth + _config.spawnPadding ||
            y < -_config.spawnPadding || 
            y > _config.worldHeight + _config.spawnPadding ||
            enemy.health == 0) {
            enemy.alive = false;
        }

        if (!enemy.alive || enemy.posX <= 0)
            it = enemies.erase(it);
        else
            ++it;
    }
}

}
