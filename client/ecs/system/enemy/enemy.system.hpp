/**
 * @file enemy.system.hpp
 * @brief Enemy spawning utilities and update loop for enemy behaviors.
 */

#pragma once

#include <cmath>
#include <algorithm>

#include "../components/components.hpp"
#include "../entity/registry.hpp"

namespace ecs::systems {
    /**
     * @brief Spawn a type-1 enemy (basic) at the given position.
     * @param reg Registry to mutate.
     * @param entityId Unique entity identifier.
     * @param x Initial X position (pixels).
     * @param y Initial Y position (pixels).
     */
    void spawnEnemyT1(
        ecs::entity &reg,
        std::uint32_t entityId,
        float x,
        float y);

    /**
     * @brief Spawn a type-2 enemy (e.g., sinusoidal) at the given position.
     * @param reg Registry to mutate.
     * @param entityId Unique entity identifier.
     * @param x Initial X position (pixels).
     * @param y Initial Y position (pixels).
     * @param phase Movement phase offset (optional).
     */
    void spawnEnemyT2(
        ecs::entity &reg,
        std::uint32_t entityId,
        float x,
        float y,
        float phase = 0.f);

    /**
     * @brief Spawn a type-3 enemy (patterned) at the given position.
     * @param reg Registry to mutate.
     * @param entityId Unique entity identifier.
     * @param x Initial X position (pixels).
     * @param y Initial Y position (pixels).
     */
    void spawnEnemyT3(
        ecs::entity &reg,
        std::uint32_t entityId,
        float x,
        float y);

    /**
     * @brief Spawn the first boss archetype.
     * @param reg Registry to mutate.
     * @param entityId Unique entity identifier.
     * @param x Initial X position (pixels).
     * @param y Initial Y position (pixels).
     */
    void spawnBoss1(
        ecs::entity &reg,
        std::uint32_t entityId,
        float x,
        float y);

    /**
     * @brief Update all enemy components (movement, AI, etc.).
     * @param reg Registry containing enemies to update.
     * @param dt Delta time (seconds) since last update.
     */
    void updateEnemies(ecs::entity &reg, float dt);
}
