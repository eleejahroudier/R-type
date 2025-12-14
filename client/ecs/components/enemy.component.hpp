/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Enemy Component header file (client)
*/

#pragma once

namespace ecs::components {
/**
     * @brief Enemy component describing an AI-controlled foe.
     */
    struct Enemy {
        /** Unique entity identifier (authoritative from server). */
        uint32_t entityId = 0;

        /** Enemy type or variant. */
        uint8_t type = 0;

        /** Horizontal position in pixels. */
        uint16_t posX = 256;
        /** Vertical position in pixels. */
        uint16_t posY = 0;

        /** Horizontal velocity in pixels per second. */
        float velX = 0.f;
        /** Vertical velocity in pixels per second. */
        float velY = 0.f;

        /** Current health points. */
        uint8_t health = 100;

        /** Alive state flag. */
        bool alive = true;
        /** Internal finite-state (behavior) indicator. */
        uint8_t state = 0;

        /**
         * Optional movement pattern helpers:
         * - amp: amplitude in pixels (e.g., for sinusoidal movement)
         * - freq: frequency in Hz
         * - phase: phase offset (radians or seconds depending on usage)
         */
        float amp = 0.f;
        float freq = 0.f;
        float phase = 0.f;

        /** Boss patrol range on the X axis. */
        float xMin = 0.f;
        float xMax = 0.f;
        /** Direction flag (+1 or -1). */
        int dir = 1;
        /** Generic speed value for patterns. */
        float speed = 0.f;

        /** Internal time accumulator (seconds). */
        float t = 0.f;
    };
}