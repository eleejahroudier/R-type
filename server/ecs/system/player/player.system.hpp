#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "../components/components.hpp"
#include "../../src/inputshandling/inputs_checking.hpp"


// Player movement functions
void moveUp(ecs::components::Player& p, float speed, float dt);
void moveDown(ecs::components::Player& p, float speed, float dt);
void moveLeft(ecs::components::Player& p, float speed, float dt);
void moveRight(ecs::components::Player& p, float speed, float dt);

void applyInputToPlayer(ecs::components::Player& p, uint8_t flags, float speed, float dt);
void checkPlayerEnemyCollisions(std::unordered_map<uint32_t, ecs::components::Player> &players, std::unordered_map<uint32_t, ecs::components::Enemy> &enemies);
// life system

// lvl system
