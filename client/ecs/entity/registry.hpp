/**
 * @file registry.hpp
 * @brief Entity registry storing game components by entity ID.
 *
 * This header declares a lightweight ECS-style registry used on the client side.
 * The registry holds per-entity components (Player, Enemy, Projectile, Sprite)
 * in separate maps keyed by a 32-bit entity identifier. It provides basic
 * upsert (insert-or-update), remove, clear, and simple rendering helpers for
 * debug/primitive drawing using SDL.
 *
 * Usage notes:
 * - The registry ignores components whose entityId is 0 to avoid accidental
 *   insertion of invalid entities.
 * - Rendering helpers are minimal and meant for quick visualization; richer
 *   rendering is handled elsewhere (see graphical subsystem).
 */

#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>
#include "../components/components.hpp"
#include <chrono>
#include <functional>

struct SDL_Renderer;
struct SDL_Texture;

namespace ecs {

    /**
     * @brief Aggregates component storages for entities.
     *
     * Each component type is stored in a dedicated unordered_map keyed by
     * the entity ID. Methods follow an insert-or-update semantics (upsert)
     * and provide basic retrieval/removal utilities.
     */
    struct entity {
        /** Player components, indexed by entity ID. */
        std::unordered_map<uint32_t, components::Player> players;
        /** Enemy components, indexed by entity ID. */
        std::unordered_map<uint32_t, components::Enemy> enemies;
        /** Projectile components, indexed by entity ID. */
        std::unordered_map<uint32_t, components::Projectile> projectiles;
        /** Sprite components, indexed by entity ID. */
        std::unordered_map<uint32_t, components::Sprite> sprites;

        /**
         * @brief Insert or update a Player component for its entityId.
         * @param c Player component to upsert.
         */
        void upsert(const components::Player &c);
        /**
         * @brief Insert or update an Enemy component for its entityId.
         * @param c Enemy component to upsert.
         */
        void upsert(const components::Enemy &c);
        /**
         * @brief Insert or update a Projectile component for its entityId.
         * @param c Projectile component to upsert.
         */
        void upsert(const components::Projectile &c);
        /**
         * @brief Insert or update a Sprite component for its entityId.
         * @param c Sprite component to upsert.
         */
        void upsert(const components::Sprite &c);

        /**
         * @brief Upsert a batch of Player components.
         * @param list Vector of Player components.
         */
        void upsert(const std::vector<components::Player> &list);
        /**
         * @brief Upsert a batch of Enemy components.
         * @param list Vector of Enemy components.
         */
        void upsert(const std::vector<components::Enemy> &list);
        /**
         * @brief Upsert a batch of Projectile components.
         * @param list Vector of Projectile components.
         */
        void upsert(const std::vector<components::Projectile> &list);
        /**
         * @brief Upsert a batch of Sprite components.
         * @param list Vector of Sprite components.
         */
        void upsert(const std::vector<components::Sprite> &list);

        /**
         * @brief Remove a Player component by entity ID.
         * @param id Entity identifier.
         */
        void removePlayer(uint32_t id);
        /**
         * @brief Remove an Enemy component by entity ID.
         * @param id Entity identifier.
         */
        void removeEnemy(uint32_t id);
        /**
         * @brief Remove a Projectile component by entity ID.
         * @param id Entity identifier.
         */
        void removeProjectile(uint32_t id);
        /**
         * @brief Remove a Sprite component by entity ID.
         * @param id Entity identifier.
         */
        void removeSprite(uint32_t id);

        /**
         * @brief Get a Player component by entity ID.
         * @param id Entity identifier.
         * @return Pointer to Player component or nullptr if not found.
         */
        components::Player *getPlayer(uint32_t id);
        /**
         * @brief Get an Enemy component by entity ID.
         * @param id Entity identifier.
         * @return Pointer to Enemy component or nullptr if not found.
         */
        components::Enemy *getEnemy(uint32_t id);
        /**
         * @brief Get a Projectile component by entity ID.
         * @param id Entity identifier.
         * @return Pointer to Projectile component or nullptr if not found.
         */
        components::Projectile *getProjectile(uint32_t id);
        /**
         * @brief Get a Sprite component by entity ID.
         * @param id Entity identifier.
         * @return Pointer to Sprite component or nullptr if not found.
         */
        components::Sprite *getSprite(uint32_t id);

        /**
         * @brief Clear all component storages (players, enemies, projectiles, sprites).
         */
        void clear();

    /**
     * @brief Optional callback invoked when an enemy is removed.
     * Signature: void(uint32_t entityId)
     */
    std::function<void(uint32_t)> onEnemyRemoved{};

        /**
         * @brief Render players using a given SDL texture (or colored rects if null).
         * @param renderer SDL renderer.
         * @param texture Optional SDL texture to draw for each player.
         * @param scale Scale factor for primitive rendering (>=1).
         */
        void renderPlayers(SDL_Renderer *renderer, SDL_Texture *texture, int scale = 1) const;
        /**
         * @brief Render enemies as colored rectangles for debugging.
         * @param renderer SDL renderer.
         * @param scale Scale factor for primitive rendering (>=1).
         */
        void renderEnemies(SDL_Renderer *renderer, int scale = 1) const;
        /**
         * @brief Render projectiles as colored rectangles for debugging.
         * @param renderer SDL renderer.
         * @param scale Scale factor for primitive rendering (>=1).
         */
        void renderProjectiles(SDL_Renderer *renderer, int scale = 1) const;
    };
}
