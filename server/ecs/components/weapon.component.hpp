/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Weapon Component header file (server ECS)
*/

#pragma once

#include <cstdint>

namespace ecs::components {
    enum class WeaponType : uint8_t {
        Interceptor = 0,
        Striker = 1,
        Defender = 2,
        Scout = 3,
    };
}
