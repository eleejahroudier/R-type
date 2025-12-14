/**
 * @file player.system.hpp
 * @brief Player spawning and sprite-creation utilities for the client ECS.
 */

#pragma once

#include "../../components/components.hpp"
#include "../../entity/registry.hpp"
#include "../projectile/projectile.system.hpp"
#include "../decode/decode.system.hpp"
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <map>

namespace ecs::systems {
	/**
	 * @brief Spawn a player component in the registry.
	 * @param reg Registry to mutate.
	 * @param name Player display name.
	 * @param entityId Entity identifier (must be non-zero to be rendered).
	 * @param x Initial X position (pixels).
	 * @param y Initial Y position (pixels).
	 */
	void spawnPlayer(
		ecs::entity &reg,
		const std::string &name,
		std::uint32_t entityId,
		std::uint16_t x,
		std::uint16_t y
	);

	/**
	 * @brief Ensure a Sprite component exists for a player entity, creating it if needed.
	 * @param reg Registry to mutate.
	 * @param entityId Target player entity ID.
	 * @param spritePath Optional explicit texture path; if empty, resolves a default.
	 */
	void createPlayerSprite(
		ecs::entity &reg,
		std::uint32_t entityId,
		const std::string &spritePath = ""
	);

	void updatePlayerAnimation(ecs::entity &reg, std::uint32_t entityId, int direction);
        
    void handlePlayerInput(ecs::entity &reg, std::uint32_t entityId, const Uint8* keyboardState);

	static std::map<std::uint32_t, int> entityCurrentRow;
    static std::map<std::uint32_t, float> entityAnimTimer;
}
