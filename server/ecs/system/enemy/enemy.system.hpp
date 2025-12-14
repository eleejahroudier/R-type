/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Tue, Sep, 2025                                                     *
 * Title           - Mirro_Rtype                                                        *
 * Description     -                                                                    *
 *     enemysis                                                                         *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ *
 *                                                                                      *
 *             ███████╗██████╗ ██╗████████╗███████╗ ██████╗██╗  ██╗                     *
 *             ██╔════╝██╔══██╗██║╚══██╔══╝██╔════╝██╔════╝██║  ██║                     *
 *             █████╗  ██████╔╝██║   ██║   █████╗  ██║     ███████║                     *
 *             ██╔══╝  ██╔═══╝ ██║   ██║   ██╔══╝  ██║     ██╔══██║                     *
 *             ███████╗██║     ██║   ██║   ███████╗╚██████╗██║  ██║                     *
 *             ╚══════╝╚═╝     ╚═╝   ╚═╝   ╚══════╝ ╚═════╝╚═╝  ╚═╝                     *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ */

#pragma once
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <random>
#include <functional>
#include "../components/components.hpp"

namespace ecs::systems {

struct EnemyWaveConfig {
    float spawnInterval = 8.f; 
    std::size_t enemiesPerWave = 5;
    float amplitude = 120.f;
    float frequency = 0.8f;
    float horizontalSpeed = 100.f;
    float verticalSpacing = 120.f;
    float worldWidth = 1920.f;
    float worldHeight = 1080.f;
    float spawnPadding = 96.f;
    std::size_t maxConcurrent = 24;
};

class EnemySystem {
public:
	EnemySystem();

	void update(float dt, std::unordered_map<uint32_t, ecs::components::Enemy>& enemies);
	void reset();
	void setConfig(const EnemyWaveConfig& cfg);
	void setDifficultyLevel(uint8_t level);
	uint8_t getDifficultyLevel() const { return _difficultyLevel; }
    using LevelChangeCallback = std::function<void()>;
    void setLevelChangeCallback(LevelChangeCallback callback) {
        _onLevelChange = std::move(callback);
    }

private:
    // Spawn functions pour chaque type
	void spawnWave(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies);
    void spawnWaveSnake(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies);
    void spawnTurrets(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies);
    void spawnTanks(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies);
    void spawnCarrier(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies);
    void spawnBoss(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies);
    void spawnMagneticModule(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies);
    void spawnMovingWall(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies);
    void spawnCrusher(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies);
    void spawnRotatingLaser(std::unordered_map<uint32_t, ecs::components::Enemy>& enemies);

    // Update functions pour chaque type
    void updateDroneWave(ecs::components::Enemy& enemy, float dt);
    void updateDroneSnake(ecs::components::Enemy& enemy, float dt);
    void updateTurret(ecs::components::Enemy& enemy, float dt);
    void updateTank(ecs::components::Enemy& enemy, float dt);
    void updateCarrier(ecs::components::Enemy& enemy, float dt, 
                      std::unordered_map<uint32_t, ecs::components::Enemy>& enemies);
    void updateMagneticModule(ecs::components::Enemy& enemy, float dt);
    void updateMovingWall(ecs::components::Enemy& enemy, float dt);
    void updateCrusher(ecs::components::Enemy& enemy, float dt);
    void updateRotatingLaser(ecs::components::Enemy& enemy, float dt);

    // Utility
	float randomBaseY(float amplitude);

	EnemyWaveConfig _config;
	float _spawnTimer;
	uint32_t _waveIndex;
	std::mt19937 _rng;
	uint8_t _difficultyLevel = 1;
    uint8_t _lastDifficultyLevel = 1;
    LevelChangeCallback _onLevelChange;
};

}