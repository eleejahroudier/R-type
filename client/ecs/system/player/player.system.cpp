#include "player.system.hpp"

void ecs::systems::spawnPlayer( ecs::entity &reg, const std::string &name, std::uint32_t entityId, std::uint16_t x, std::uint16_t y) {
    ecs::components::Player p;

    p.name = name;
    p.entityId = entityId;
    p.posX = x;
    p.posY = y;
    p.health = 100;
    p.shield = 0;
    p.level = 1;
    p.xp = 0;
    p.weapon = 0;
    p.fire_elapsed = 0.f;
    p.fire_cd = 0.25f;
    p.isBlinking = false;
    p.blinkTimer = 0.0f;
    p.blinkDuration = 2.5f;
    p.alive = true;
    reg.upsert(p);
    createPlayerSprite(reg, entityId);
}

void ecs::systems::createPlayerSprite( ecs::entity &reg, std::uint32_t entityId, const std::string &spritePath) {
    ecs::components::Sprite sprite{};
    std::string defaultPath = "client/assets/sprites/r-typesheet42.gif";
    std::string fullPath = "";

    sprite.entityId = entityId;
    sprite.scale = 2.0f;
    sprite.visible = true;
    
    sprite.srcW = 33;
    sprite.srcH = 17;

    sprite.srcX = 0;
    sprite.srcY = 34;
    
    if (spritePath.empty()) {
        const char* prefixes[] = {"", "../", "../../", "../../../"};
        for (const char* prefix : prefixes) {
            fullPath = std::string(prefix) + defaultPath;
            if (FILE* f = fopen(fullPath.c_str(), "rb")) {
                fclose(f);
                sprite.texturePath = fullPath;
                break;
            }
        }
        if (sprite.texturePath.empty())
            sprite.texturePath = defaultPath;
    } else
        sprite.texturePath = spritePath;
    reg.upsert(sprite);
}

void ecs::systems::updatePlayerAnimation(ecs::entity &reg, std::uint32_t entityId, int direction) {
    auto sprite = reg.getSprite(entityId);
    if (!sprite)
        return;

    const int SPRITE_WIDTH = 33;
    const int SPRITE_HEIGHT = 17;
    const float ANIMATION_SPEED = 0.05f;
    
    if (entityCurrentRow.find(entityId) == entityCurrentRow.end()) {
        entityCurrentRow[entityId] = 2;
        entityAnimTimer[entityId] = 0.0f;
    }
    
    int& currentRow = entityCurrentRow[entityId];
    float& animationTimer = entityAnimTimer[entityId];
    int targetRow = 2;
    
    if (direction > 0) {
        targetRow = 4;
    } else if (direction < 0) {
        targetRow = 0;
    } else {
        targetRow = 2;
    }
    
    if (currentRow != targetRow) {
        animationTimer += 0.016f;
        
        if (animationTimer >= ANIMATION_SPEED) {
            animationTimer = 0.0f;
            
            if (currentRow < targetRow) {
                currentRow++;
            } else if (currentRow > targetRow) {
                currentRow--;
            }
        }
    } else {
        animationTimer = 0.0f;
    }
    
    sprite->srcY = 0;
    sprite->srcX = currentRow * SPRITE_WIDTH;
    
    reg.upsert(*sprite);
}

void ecs::systems::handlePlayerInput(ecs::entity &reg, std::uint32_t entityId, const Uint8* keyboardState) {
    if (!keyboardState)
        return;
    
    int direction = 0;
    bool upPressed = keyboardState[SDL_SCANCODE_UP] || keyboardState[SDL_SCANCODE_W];
    bool downPressed = keyboardState[SDL_SCANCODE_DOWN] || keyboardState[SDL_SCANCODE_S];
    
    if (downPressed && !upPressed) {
        direction = 1;
    } else if (upPressed && !downPressed) {
        direction = -1;
    }
    
    updatePlayerAnimation(reg, entityId, direction);
}
