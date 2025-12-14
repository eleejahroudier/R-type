/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Tue, Sep, 2025                                                     *
 * Title           - Mirro_Rtype                                                        *
 * Description     -                                                                    *
 *     components                                                                       *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ *
 *                                                                                      *
 *         ░        ░       ░░        ░        ░        ░░      ░░  ░░░░  ░             *
 *         ▒  ▒▒▒▒▒▒▒  ▒▒▒▒  ▒▒▒▒  ▒▒▒▒▒▒▒  ▒▒▒▒  ▒▒▒▒▒▒▒  ▒▒▒▒  ▒  ▒▒▒▒  ▒             *
 *         ▓      ▓▓▓       ▓▓▓▓▓  ▓▓▓▓▓▓▓  ▓▓▓▓      ▓▓▓  ▓▓▓▓▓▓▓        ▓             *
 *         █  ███████  ██████████  ███████  ████  ███████  ████  █  ████  █             *
 *         █        █  ███████        ████  ████        ██      ██  ████  █             *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ */

/**
 * @file components.hpp
 * @brief ECS component definitions used by the client (rendering and gameplay state).
 *
 * This file declares plain data components for an entity-component system (ECS):
 * Player, Enemy, Projectile, Sprite and Scene. Components are POD-like structs
 * with default values; logic and rendering are provided by systems and the
 * graphical layer.
 */


#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "projectile.component.hpp"
#include "player.component.hpp"
#include "enemy.component.hpp"

namespace ecs::components {
    /**
     * @brief Sprite component for textured rendering and animation.
     */
    struct Sprite {
        /** Owning entity identifier. */
        uint32_t entityId = 0;

        /** Filesystem path to the sprite texture (resolved at runtime). */
        std::string texturePath;

        /** Logical width in pixels (defaults to 32). */
        int width = 32;
        /** Logical height in pixels (defaults to 32). */
        int height = 32;

        /** X offset in the source spritesheet (pixels). */
        int srcX = 0;
        /** Y offset in the source spritesheet (pixels). */
        int srcY = 0;
        /** Source width in the spritesheet (pixels). */
        int srcW = 32;
        /** Source height in the spritesheet (pixels). */
        int srcH = 32;

        /** Rendering scale factor. */
        float scale = 1.0f;

        /** Rotation angle in degrees. */
        float rotation = 0.0f;

        /** Number of animation frames. */
        int frameCount = 1;
        /** Current animation frame index. */
        int currentFrame = 0;
        /** Seconds per animation frame. */
        float animationSpeed = 0.1f;
        /** Internal animation timer accumulator. */
        float animationTimer = 0.0f;
        /** Whether the sprite is animated. */
        bool animated = false;

        /** Visibility flag. */
        bool visible = true;
    };

    /**
     * @brief Scene aggregate component for level/background and transient lists.
     */
    struct Scene {
        /** Background asset path for the scene. */
        std::string backgroundAsset;
        /** Snapshot of player entities. */
        std::vector<Player> players;
        /** Snapshot of enemy entities. */
        std::vector<Enemy> enemies;
        /** Snapshot of active projectiles. */
        std::vector<Projectile> projectiles;
    };
}