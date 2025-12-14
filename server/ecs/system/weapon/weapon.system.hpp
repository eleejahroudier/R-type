

#pragma once

#include <cstdint>
#include <unordered_map>
#include <iostream>
#include "../components/components.hpp"
#include "../../src/inputshandling/inputs_checking.hpp"

namespace ecs::systems::weapon {

    void applyWeaponInput(
        std::unordered_map<uint32_t, uint8_t> &lastInputFlags,
        std::pair<const uint32_t, uint8_t> &kv,
        ecs::components::Player &player
    );

    /**
     * @brief Weapon: Interceptor
     *        Base: single straight laser (fast)
     *        Special: Double Pulse (two fast low-dmg)
     * @param projectiles
     * @param player
     * @param playerId
     */
    void fireBaseInterceptor(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId);
    void fireSpecialInterceptor(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId);

    /**
     * @brief Weapon: Striker
     *        Base: two diagonal lasers (V)
     *        Special: Tri-shot (cone)
     * @param projectiles
     * @param player
     * @param playerId
     */
    void fireBaseStriker(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId);
    void fireSpecialStriker(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId);

    /**
     * @brief Weapon: Defender
     *        Base: slow but powerful
     *        Special: Shield Burst (clear nearby enemy projectiles)
     * @param projectiles
     * @param player
     * @param playerId
     */
    void fireBaseDefender(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId);
    void fireSpecialDefender(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player);

    /**
     * @brief Weapon: Scout
     *        Base: tiny bullets at very high cadence
     *        Special: thin piercing beam (laser)
     * @param projectiles
     * @param player
     * @param playerId
     */
    void fireBaseScout(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId);
    void fireSpecialScout(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId);

}
