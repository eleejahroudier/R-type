#include "enemy.system.hpp"

void ecs::systems::spawnEnemyT1(
    ecs::entity &reg,
    std::uint32_t entityId,
    float x,
    float y)
{
    ecs::components::Enemy e;

    e.entityId = entityId;
    e.type = 1;
    e.posX = static_cast<std::uint16_t>(x);
    e.posY = static_cast<std::uint16_t>(y);
    e.velX = -120.f;
    e.velY = 0.f;
    e.health = 2;
    e.alive = true;
    e.speed = 120.f;
    reg.upsert(e);
}

void ecs::systems::spawnEnemyT2(
    ecs::entity &reg,
    std::uint32_t entityId,
    float x,
    float y,
    float phase)
{
    ecs::components::Enemy e;

    e.entityId = entityId;
    e.type = 2;
    e.posX = static_cast<std::uint16_t>(x);
    e.posY = static_cast<std::uint16_t>(y);
    e.velX = -140.f;
    e.velY = 0.f;
    e.health = 4;
    e.alive = true;
    e.amp = 48.f;
    e.freq = 1.2f;
    e.phase = phase;
    e.speed = 140.f;
    reg.upsert(e);
}

void ecs::systems::spawnEnemyT3(
    ecs::entity &reg,
    std::uint32_t entityId,
    float x,
    float y)
{
    ecs::components::Enemy e;

    e.entityId = entityId;
    e.type = 3;
    e.posX = static_cast<std::uint16_t>(x);
    e.posY = static_cast<std::uint16_t>(y);
    e.velX = -110.f;
    e.velY = 0.f;
    e.health = 6;
    e.alive = true;
    e.speed = 110.f;
    reg.upsert(e);
}

void ecs::systems::spawnBoss1(
    ecs::entity &reg,
    std::uint32_t entityId,
    float x,
    float y)
{
    ecs::components::Enemy e;

    e.entityId = entityId;
    e.type = 101;
    e.posX = static_cast<std::uint16_t>(x);
    e.posY = static_cast<std::uint16_t>(y);
    e.velX = -80.f;
    e.velY = 0.f;
    e.health = 180;
    e.alive = true;
    e.xMin = x - 260.f;
    e.xMax = x + 260.f;
    e.speed = 80.f;
    e.dir = 1;
    reg.upsert(e);
}

void ecs::systems::updateEnemies(ecs::entity &reg, float dt)
{
    for (auto &kv : reg.enemies) {
        auto &e = kv.second;
        if (!e.alive)
            continue;
        e.t += dt;
        if (e.type == 1) {
            e.posX = static_cast<std::uint16_t>(std::max(0.f, e.posX + e.velX * dt));
        } else if (e.type == 2) {
            float baseY = static_cast<float>(e.posY);
            float y = baseY + e.amp * std::sin(2.f * 3.1415926f * e.freq * (e.t + e.phase));
            e.posX = static_cast<std::uint16_t>(std::max(0.f, e.posX + e.velX * dt));
            e.posY = static_cast<std::uint16_t>(std::clamp(y, 0.f, 65535.f));
        } else if (e.type == 3) {
            e.posX = static_cast<std::uint16_t>(std::max(0.f, e.posX + e.velX * dt));
        } else if (e.type == 101) {
            float xf = static_cast<float>(e.posX) + (e.dir > 0 ? 1.f : -1.f) * e.speed * dt;
            if (xf < e.xMin) {
                xf = e.xMin;
                e.dir = 1;
            }
            if (xf > e.xMax) {
                xf = e.xMax;
                e.dir = -1;
            }
            e.posX = static_cast<std::uint16_t>(std::clamp(xf, 0.f, 65535.f));
        }
    }
}
