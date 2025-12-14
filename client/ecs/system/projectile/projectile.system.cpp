#include "projectile.system.hpp"

void ecs::systems::spawnProjectile(
    ecs::entity &reg,
    std::uint32_t entityId,
    std::uint8_t type,
    std::uint8_t owner,
    float x,
    float y,
    float vx,
    float vy,
    std::uint8_t damage,
    std::uint16_t hitRadius,
    float maxLifetime,
    int16_t pierce)
{
    ecs::components::Projectile pr;

    pr.entityId = entityId;
    pr.type = type;
    pr.owner = owner;
    pr.posX = x;
    pr.posY = y;
    pr.velX = vx;
    pr.velY = vy;
    pr.damage = damage;
    pr.hitRadius = hitRadius;
    pr.maxLifetime = maxLifetime;
    pr.lifetime = 0.f;
    pr.pierceCount = pierce;
    pr.active = true;
    reg.upsert(pr);
    
    createProjectileSprite(reg, entityId, type);
}

void ecs::systems::updateProjectiles(ecs::entity &reg, float dt)
{
    std::vector<std::uint32_t> toDisable;
    
    static std::chrono::steady_clock::time_point lastAnimUpdate = std::chrono::steady_clock::now();
    static int globalAnimFrame = 0;
    
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastAnimUpdate).count();

    const int frameDelayMs = 1000;
    
    if (elapsed >= frameDelayMs) {
        globalAnimFrame = (globalAnimFrame + 1) % 12;
        lastAnimUpdate = now;
    }

    for (auto &kv : reg.projectiles) {
        auto &pr = kv.second;
        if (!pr.active)
            continue;
            
        pr.posX += pr.velX * dt;
        pr.posY += pr.velY * dt;
        pr.lifetime += dt;
        
        if (pr.type == 4 || pr.type == 7) {
            auto spriteIt = reg.sprites.find(pr.entityId);
            if (spriteIt != reg.sprites.end()) {
                auto &sprite = spriteIt->second;
                
                const int frameWidth = 17;
                
                sprite.srcX = globalAnimFrame * frameWidth;
                sprite.srcY = 0;
                sprite.srcW = frameWidth;
                sprite.srcH = 18;
            }
        }
        
        if (pr.lifetime >= pr.maxLifetime) {
            pr.active = false;
            toDisable.push_back(pr.entityId);
        }
    }
    
    for (auto id : toDisable) {
        reg.removeProjectile(id);
        reg.removeSprite(id);
    }
}

void ecs::systems::createProjectileSprite(
    ecs::entity &reg,
    std::uint32_t entityId,
    std::uint8_t projectileType,
    const std::string &spritePath)
{
    ecs::components::Sprite sprite{};
    
    sprite.entityId = entityId;
    sprite.scale = 0.15f;
    sprite.visible = true;
    sprite.rotation = -90.0f;
    
    if (projectileType == 7) {
        projectileType = 4;
    }
    if (projectileType == 4) {
        sprite.scale = 2.0f;
        sprite.rotation = 0.0f;
        sprite.srcX = 0;
        sprite.srcY = 0;
        sprite.srcW = 18;
        sprite.srcH = 18;
    } else {
        sprite.srcW = 0;
        sprite.srcH = 0;
    }

    if (spritePath.empty()) {
        std::string missileFile;
        if (projectileType >= 1 && projectileType <= 4) {
            missileFile = "Missile_" + std::to_string(projectileType) + "_Flying_000.png";
        } else {
            missileFile = "Missile_1_Flying_000.png";
        }
        
        std::string defaultPath = "client/assets/Sprite_element/PNG/Sprites/Missile/" + missileFile;
        sprite.texturePath = defaultPath;
    } else {
        sprite.texturePath = spritePath;
    }
    reg.upsert(sprite);
}
