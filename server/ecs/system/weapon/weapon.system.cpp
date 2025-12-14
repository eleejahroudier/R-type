#include "weapon.system.hpp"
#include "projectile/projectile.system.hpp"

// ---------------------------------------------
// Weapon: Interceptor
// Base: single straight laser (fast) - Low damage due to high fire rate
// Special: Double Pulse (two fast low-dmg)
void ecs::systems::weapon::fireBaseInterceptor(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId)
{
    float x, y = 0.f;

    if (player.fire_elapsed < player.fire_cd * 0.7f)
        return;
    player.fire_elapsed = 0.f;
    x = static_cast<float>(player.posX) + 48.f;
    y = static_cast<float>(player.posY) + 16.f;
    ecs::systems::projectile::spawnSimpleProjectile(projectiles, 0, x, y, 900.f, 0.f, 10, 5, 2.5f, 1, playerId);
}

void ecs::systems::weapon::fireSpecialInterceptor(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId)
{
    float x, y = 0.f;

    if (player.special_elapsed < player.special_cd * 0.5f)
        return;
    player.special_elapsed = 0.f;
    x = static_cast<float>(player.posX) + 48.f;
    y = static_cast<float>(player.posY) + 16.f;
    ecs::systems::projectile::spawnSimpleProjectile(projectiles, 0, x, y - 4.f, 950.f, 0.f, 8, 4, 2.2f, 1, playerId);
    ecs::systems::projectile::spawnSimpleProjectile(projectiles, 0, x, y + 4.f, 950.f, 0.f, 8, 4, 2.2f, 1, playerId);
}

// ---------------------------------------------
// Weapon: Striker
// Base: two diagonal lasers (V) - Medium damage for balanced weapon
// Special: Tri-shot (cone)
void ecs::systems::weapon::fireBaseStriker(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId)
{
    float x, y = 0.f;

    if (player.fire_elapsed < player.fire_cd)
        return;
    player.fire_elapsed = 0.f;
    x = static_cast<float>(player.posX) + 48.f;
    y = static_cast<float>(player.posY) + 16.f;
    ecs::systems::projectile::spawnSimpleProjectile(projectiles, 0, x, y, 800.f, -200.f, 14, 6, 2.5f, 1, playerId);
    ecs::systems::projectile::spawnSimpleProjectile(projectiles, 0, x, y, 800.f,  200.f, 14, 6, 2.5f, 1, playerId);
}

void ecs::systems::weapon::fireSpecialStriker(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId)
{
    float x, y = 0.f;

    if (player.special_elapsed < player.special_cd)
        return;
    player.special_elapsed = 0.f;
    x = static_cast<float>(player.posX) + 48.f;
    y = static_cast<float>(player.posY) + 16.f;
    ecs::systems::projectile::spawnSimpleProjectile(projectiles, 0, x, y, 850.f, 0.f, 16, 6, 2.5f, 1, playerId);
    ecs::systems::projectile::spawnSimpleProjectile(projectiles, 0, x, y, 820.f, -180.f, 16, 6, 2.5f, 1, playerId);
    ecs::systems::projectile::spawnSimpleProjectile(projectiles, 0, x, y, 820.f,  180.f, 16, 6, 2.5f, 1, playerId);
}

// ---------------------------------------------
// Weapon: Defender
// Base: slow but powerful - High damage compensates for low fire rate
// Special: Shield Burst (clear nearby enemy projectiles)
void ecs::systems::weapon::fireBaseDefender(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId)
{
    float x, y = 0.f;

    if (player.fire_elapsed < player.fire_cd * 1.2f)
        return;
    player.fire_elapsed = 0.f;
    x = static_cast<float>(player.posX) + 48.f;
    y = static_cast<float>(player.posY) + 16.f;
    ecs::systems::projectile::spawnSimpleProjectile(projectiles, 0, x, y, 600.f, 0.f, 35, 8, 2.8f, 1, playerId);
}

void ecs::systems::weapon::fireSpecialDefender(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player)
{
    const float cx = static_cast<float>(player.posX) + 32.f;
    const float cy = static_cast<float>(player.posY) + 16.f;
    const float radius = 140.f;
    const float r2 = radius * radius;
    float dx, dy = 0.f;

    if (player.special_elapsed < player.special_cd * 1.2f)
        return;
    player.special_elapsed = 0.f;
    for (auto &p : projectiles) {
        if (!p.active || p.owner != 1)
            continue;
        dx = p.posX - cx;
        dy = p.posY - cy;
        if (dx*dx + dy*dy <= r2)
            p.active = false;
    }
}

// ---------------------------------------------
// Weapon: Scout
// Base: tiny bullets at very high cadence - Very low damage per shot
// Special: thin piercing beam (laser)
void ecs::systems::weapon::fireBaseScout(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId)
{
    float x, y = 0.f;

    if (player.fire_elapsed < player.fire_cd * 0.25f)
        return;
    player.fire_elapsed = 0.f;
    x = static_cast<float>(player.posX) + 48.f;
    y = static_cast<float>(player.posY) + 16.f;
    ecs::systems::projectile::spawnSimpleProjectile(projectiles, 0, x, y, 1000.f, 0.f, 5, 4, 2.0f, 2, playerId);
}

void ecs::systems::weapon::fireSpecialScout(std::vector<ecs::components::Projectile> &projectiles, ecs::components::Player &player, uint32_t playerId)
{
    float x, y = 0.f;

    if (player.special_elapsed < player.special_cd * 0.8f)
        return;
    player.special_elapsed = 0.f;
    x = static_cast<float>(player.posX) + 48.f;
    y = static_cast<float>(player.posY) + 16.f;
    ecs::systems::projectile::spawnLaser(projectiles, 0, x, y, 1.f, 0.f, 900.f, 14, 2, 0.12f, playerId);
}

void ecs::systems::weapon::applyWeaponInput(
    std::unordered_map<uint32_t, uint8_t> &lastInputFlags,
    std::pair<const uint32_t, uint8_t> &kv,
    ecs::components::Player &player)
{
    const uint32_t pid = kv.first;
    const uint8_t newFlags = kv.second;
    const auto it = lastInputFlags.find(pid);
    const uint8_t prevFlags = (it == lastInputFlags.end()) ? 0 : it->second;
        const bool prevPressed = (prevFlags & INPUT_INTERACT) != 0;
        const bool nowPressed = (newFlags & INPUT_INTERACT) != 0;
    const bool risingEdge = nowPressed && !prevPressed;

    lastInputFlags[pid] = newFlags;
    if (!risingEdge)
        return;
        uint8_t next = static_cast<uint8_t>((static_cast<int>(player.weapon) + 1) % 4);
        player.weapon = next;
        std::cout << "[SERVER] Player " << pid << " switched weapon to " << (int)player.weapon << std::endl;
}
