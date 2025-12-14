#pragma once

#include <cstdint>
#include <atomic>

/**
	 * @brief PLAYER COMPONENT
       @file components.hpp
       @returns A unique entity ID.
	 */
namespace ecs {
inline std::atomic<uint32_t> &entityCounter() {
    static std::atomic<uint32_t> counter{1};
    return counter;
}

inline uint32_t generateUniqueId() {
    return entityCounter().fetch_add(1, std::memory_order_relaxed);
}
}
