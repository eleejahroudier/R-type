/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Decode system implementation
*/

#include "decode.system.hpp"

namespace {
	inline bool read_u8(const uint8_t* data, size_t size, size_t& off, uint8_t& out)
    {
		if (off + 1 > size)
            return false;
        out = data[off++];
        return true;
    }

	inline bool read_u16_le(const uint8_t* data, size_t size, size_t& off, uint16_t& out)
    {
		if (off + 2 > size)
            return false;
        out = (uint16_t)(data[off] | (data[off+1] << 8));
        off += 2;
        return true;
    }

	inline bool read_u32_le(const uint8_t* data, size_t size, size_t& off, uint32_t& out)
    {
		if (off + 4 > size)
            return false;
        out = (uint32_t)(data[off] | (data[off+1] << 8) | (data[off+2] << 16) | (data[off+3] << 24));
        off += 4;
        return true;
    }

	inline bool read_string_with_len(const uint8_t* data, size_t size, size_t& off, std::string& out)
    {
		uint8_t len;

        if (!read_u8(data, size, off, len))
            return false;
        if (off + len > size)
            return false;
        out.assign(reinterpret_cast<const char*>(data + off), len);
        off += len;
        return true;
    }

	bool decodePlayerFromStreamLocal(const uint8_t* data, size_t size, size_t& off, ecs::components::Player& out)
	{
		uint8_t tmp8;

		if (!read_string_with_len(data, size, off, out.name))
            return false;
		if (!read_u32_le(data, size, off, out.entityId))
            return false;
		if (!read_u16_le(data, size, off, out.posX))
            return false;
		if (!read_u16_le(data, size, off, out.posY))
            return false;
		if (!read_u8(data, size, off, tmp8))
            return false;
        out.health = tmp8;
		if (!read_u8(data, size, off, tmp8))
            return false;
        out.shield = tmp8;
		if (!read_u8(data, size, off, tmp8))
            return false;
        out.level = tmp8;
		if (!read_u16_le(data, size, off, out.xp))
            return false;
		if (!read_u8(data, size, off, out.weapon))
            return false;
		if (!read_u8(data, size, off, tmp8))
            return false;
        out.alive = tmp8 != 0;
        
        // Blink system data
        if (!read_u8(data, size, off, tmp8))
            return false;
        out.isBlinking = tmp8 != 0;
        
        uint16_t blinkTimerMs;
        if (!read_u16_le(data, size, off, blinkTimerMs))
            return false;
        out.blinkTimer = static_cast<float>(blinkTimerMs) / 1000.0f; // Convert back to seconds
        
		return true;
	}

	bool decodeEnemyFromStreamLocal(const uint8_t* data, size_t size, size_t& off, ecs::components::Enemy& out)
	{
        uint8_t type;
        uint8_t tmp8;

		if (!read_u32_le(data, size, off, out.entityId))
            return false;
		if (!read_u8(data, size, off, type))
            return false;
        out.type = type;
		if (!read_u16_le(data, size, off, out.posX))
            return false;
		if (!read_u16_le(data, size, off, out.posY))
            return false;
		if (!read_u8(data, size, off, tmp8))
            return false;
        out.health = tmp8;
		if (!read_u8(data, size, off, tmp8))
            return false;
        out.state = tmp8;
		if (!read_u8(data, size, off, tmp8))
            return false;
        out.alive = tmp8 != 0;
		return true;
	}
}


bool ecs::systems::decodePlayer(const uint8_t* data, size_t size, ecs::components::Player& out)
{
    size_t off = 0;

    return decodePlayerFromStreamLocal(data, size, off, out);
}

bool ecs::systems::decodePlayersSection(const uint8_t* data, size_t size, size_t &offset, ecs::entity &registry)
{
	uint32_t player_count;
    uint32_t client_id;
    ecs::components::Player player;

	if (!read_u32_le(data, size, offset, player_count))
        return false;
	for (uint32_t i = 0; i < player_count; i++) {
		if (!read_u32_le(data, size, offset, client_id))
            return false;
		if (!decodePlayerFromStreamLocal(data, size, offset, player))
            return false;
		registry.upsert(player);
		auto *existingSprite = registry.getSprite(player.entityId);
		if (!existingSprite)
			ecs::systems::createPlayerSprite(registry, player.entityId);
	}
	return true;
}

bool ecs::systems::decodeEnemiesSection(const uint8_t* data, size_t size, size_t &offset, ecs::entity &registry)
{
	uint32_t enemy_count;
    std::unordered_set<uint32_t> alive;
    ecs::components::Enemy e;

	if (!read_u32_le(data, size, offset, enemy_count))
        return false;
	alive.reserve(enemy_count);
	for (uint32_t i = 0; i < enemy_count; i++) {
		if (!decodeEnemyFromStreamLocal(data, size, offset, e))
            return false;
		if (!e.alive)
            continue;
		registry.upsert(e);
        alive.insert(e.entityId);
	}
    for (auto it = registry.enemies.begin(); it != registry.enemies.end();) {
        if (alive.find(it->first) == alive.end()) {
            uint32_t eid = it->first;
            ++it;
            registry.removeEnemy(eid);
        } else {
            ++it;
        }
    }
	return true;
}

bool ecs::systems::decodeProjectilesSection(const uint8_t* data, size_t size, size_t &offset, ecs::entity &registry)
{
	ecs::components::Projectile proj;
    uint32_t projectile_count = 0;
    uint8_t owner = 0, ptype = 0;
    uint32_t shooterId = 0;
    uint16_t px = 0, py = 0;
    int16_t vx = 0, vy = 0;
    uint16_t lifeMs = 0;
    uint16_t tmp16;
    uint32_t h = 1469598103u;

	if (offset >= size)
        return true;
    if (size - offset < 4)
        return true;
    if (!read_u32_le(data, size, offset, projectile_count))
        return true;
    registry.projectiles.clear();
	for (uint32_t i = 0; i < projectile_count; i++) {
        // w projectile bytes expected: 2 (owner+type) + 4 (shooterId) + 2+2 (pos) + 2+2 (vel) + 2 (life) = 16
        if (offset + 16 > size) {
            std::cerr << "[WARN] Truncated projectile block (" << i << "/" << projectile_count << ")" << std::endl;
            break;
        }
		owner = data[offset++];
		ptype = data[offset++];
        if (!read_u32_le(data, size, offset, shooterId))
            break;
		if (!read_u16_le(data, size, offset, px))
            break;
		if (!read_u16_le(data, size, offset, py))
            break;
		if (!read_u16_le(data, size, offset, tmp16))
            break;
        vx = (int16_t)tmp16;
		if (!read_u16_le(data, size, offset, tmp16))
            break;
        vy = (int16_t)tmp16;
		if (!read_u16_le(data, size, offset, lifeMs))
            break;
        auto mix=[&](uint32_t v) {
            h ^= v;
            h *= 16777619u;
        };
		mix(i);
        mix(px);
        mix(py);
        mix((uint32_t)vx);
        mix((uint32_t)vy);
		proj.entityId = h;
        proj.owner = owner;
        proj.type = ptype;
        proj.shooterId = shooterId;
		proj.posX = (float)px;
        proj.posY = (float)py;
        proj.velX = (float)vx;
        proj.velY = (float)vy;
        if ((ecs::components::ProjectileType)ptype == ecs::components::ProjectileType::Laser)
            proj.beamLength = 900.f;
		proj.maxLifetime = 3.f;
        proj.lifetime = std::max(0.f, proj.maxLifetime - (lifeMs / 1000.f));
		proj.active = true;
		registry.upsert(proj);
		auto *spr = registry.getSprite(proj.entityId);
		if (!spr)
            ecs::systems::createProjectileSprite(registry, proj.entityId, ptype);
	}
	return true;
}

bool ecs::systems::decodeGameState(const uint8_t* data, size_t size, ecs::entity &registry)
{
    size_t offset = 1;

	if (size < 5 || data[0] != 0x07)
        return false;
	if (!decodePlayersSection(data, size, offset, registry))
        return false;
	if (!decodeEnemiesSection(data, size, offset, registry))
        return false;
	if (!decodeProjectilesSection(data, size, offset, registry))
        return false;
	return true;
}
