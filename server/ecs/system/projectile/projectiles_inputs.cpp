/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Inputs projectile system functions (server ECS)
*/

#include "projectile.system.hpp"
#include "../../components/weapon.component.hpp"
#include "../weapon/weapon.system.hpp"

void ecs::systems::projectile::applyPlayerProjectileInputs(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId, uint8_t flags, float dt)
{
    if (!player.alive)
        return;
    player.fire_elapsed += dt;
    player.special_elapsed += dt;

    const auto w = static_cast<ecs::components::WeaponType>(player.weapon);
    if (flags & INPUT_SHOOT) {
        switch (w) {
            case ecs::components::WeaponType::Interceptor:
                ecs::systems::weapon::fireBaseInterceptor(projectiles, player, playerId);
                break;
            case ecs::components::WeaponType::Striker:
                ecs::systems::weapon::fireBaseStriker(projectiles, player, playerId);
                break;
            case ecs::components::WeaponType::Defender:
                ecs::systems::weapon::fireBaseDefender(projectiles, player, playerId);
                break;
            case ecs::components::WeaponType::Scout:
                ecs::systems::weapon::fireBaseScout(projectiles, player, playerId);
                break;
        }
    }
    if (flags & INPUT_SPECIAL) {
        switch (w) {
            case ecs::components::WeaponType::Interceptor:
                ecs::systems::weapon::fireSpecialInterceptor(projectiles, player, playerId);
                break;
            case ecs::components::WeaponType::Striker:
                ecs::systems::weapon::fireSpecialStriker(projectiles, player, playerId);
                break;
            case ecs::components::WeaponType::Defender:
                ecs::systems::weapon::fireSpecialDefender(projectiles, player);
                break;
            case ecs::components::WeaponType::Scout:
                ecs::systems::weapon::fireSpecialScout(projectiles, player, playerId);
                break;
        }
    }
}
