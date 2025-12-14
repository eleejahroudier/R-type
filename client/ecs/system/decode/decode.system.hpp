/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Decode system
*/

/**
 * @file decode.system.hpp
 * @brief High-level binary decoding API for server -> client game state packets.
 *
 * This header exposes modular decoding functions used by the client to parse
 * the authoritative game state sent by the server over UDP. The packet format
 * (opcode 0x07) is currently:
 *
 * | Byte(s) | Field                               | Description                           |
 * |---------|-------------------------------------|---------------------------------------|
 * | 0       | opcode (= 0x07)                     | Identifies a game state snapshot      |
 * | 1..4    | player_count (uint32 LE)            | Number of player entries              |
 * | ...     | Repeated player blocks              | See Player encoding below             |
 * | 4+...   | enemy_count (uint32 LE)             | Number of enemy entries               |
 * | ...     | Repeated enemy blocks               | See Enemy encoding below              |
 * | ...     | projectile_count (uint32 LE)        | Number of projectile entries          |
 * | ...     | Repeated projectile blocks          | See Projectile encoding below         |
 *
 * Player encoding:
 *   uint8  nameLen
 *   bytes  name (ASCII, length = nameLen)
 *   uint32 entityId
 *   uint16 posX
 *   uint16 posY
 *   uint8  health
 *   uint8  shield
 *   uint8  level
 *   uint16 xp
 *   uint8  weapon
 *   uint8  alive (0/1)
 *
 * Enemy encoding:
 *   uint32 entityId
 *   uint8  type
 *   uint16 posX
 *   uint16 posY
 *   uint8  health
 *   uint8  state
 *   uint8  alive (0/1)
 *
 * Projectile encoding:
 *   uint8  owner (0=player,1=enemy,2=neutral)
 *   uint8  type (weapon / pattern type)
 *   uint32 shooterId (client/player id who fired; 0 if none)
 *   uint16 posX
 *   uint16 posY
 *   int16  velX
 *   int16  velY
 *   uint16 remainingLifeMs (time before expiration)
 *
 * Design notes:
 * - The client does not receive a server-side projectile entityId; a stable
 *   hash is generated per snapshot (index + position + velocity) when decoding.
 * - Sections are strictly ordered; early termination of a malformed trailing
 *   section (e.g. truncated projectiles) is tolerated without invalidating
 *   already decoded players / enemies.
 * - All functions operate with a shared mutable offset (size_t&) when decoding
 *   subsections to allow modular composition.
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <string>
#include <iostream>

#include "../../entity/registry.hpp"
#include "../../components/components.hpp"
#include "../player/player.system.hpp"
#include "../projectile/projectile.system.hpp"

namespace ecs::systems {

	/**
	 * @brief Decode a standalone Player structure from a raw buffer.
	 * @param data Pointer to the raw byte buffer.
	 * @param size Size (in bytes) of the buffer.
	 * @param out  Output Player component populated on success.
	 * @return true if the whole Player block was successfully decoded.
	 * @return false if the buffer is too short or malformed.
	 */
	bool decodePlayer(const uint8_t* data, size_t size, ecs::components::Player& out);

	/**
	 * @brief Decode the Players section of a game state packet.
	 * @param data   Raw packet buffer.
	 * @param size   Buffer size in bytes.
	 * @param offset In/Out current parsing position; advanced past the section.
	 * @param registry ECS registry to mutate.
	 * @return true on success, false on malformed input.
	 */
	bool decodePlayersSection(const uint8_t* data, size_t size, size_t &offset, ecs::entity &registry);

	/**
	 * @brief Decode the Enemies section of a game state packet.
	 * @param data   Raw packet buffer.
	 * @param size   Buffer size in bytes.
	 * @param offset In/Out parsing cursor.
	 * @param registry ECS registry to mutate.
	 * @return true on success; false if truncated before completing the section.
	 */
	bool decodeEnemiesSection(const uint8_t* data, size_t size, size_t &offset, ecs::entity &registry);

	/**
	 * @brief Decode the Projectiles section of a game state packet.
	 * @param data   Raw packet buffer.
	 * @param size   Buffer size in bytes.
	 * @param offset In/Out parsing cursor.
	 * @param registry ECS registry to mutate.
	 * @return true always unless an early structural read (count) fails.
	 */
	bool decodeProjectilesSection(const uint8_t* data, size_t size, size_t &offset, ecs::entity &registry);

	/**
	 * @brief Decode a full game state snapshot (opcode 0x07) into the registry.
	 * @param data Raw packet buffer (must start with opcode 0x07).
	 * @param size Buffer size in bytes.
	 * @param registry ECS registry mutated to reflect authoritative state.
	 * @return true if the snapshot header & required sections decoded correctly.
	 * @return false if the opcode is invalid or an essential section broke.
	 */
	bool decodeGameState(const uint8_t* data, size_t size, ecs::entity &registry);
}
