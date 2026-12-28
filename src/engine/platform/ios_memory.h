#pragma once
#include <cstdint>

namespace pt {
// Unknown memory uses the conservative profile; larger devices keep the existing limit.
constexpr uint32_t IosTextureLimitForMemory(uint64_t bytes) {
    return bytes <= 4ull * 1024 * 1024 * 1024 ? 512u : 1024u;
}
uint32_t IosTextureLimit();

// Older iPhones expand BC textures to RGBA in shared memory. Reserve the full
// profile for the hallway's color maps and UI. Detail maps and the separate
// TGS scene get one fewer mip on the low-memory profile.
inline uint32_t IosDetailTextureLimit() {
    const uint32_t limit = IosTextureLimit();
    return limit <= 512u ? 256u : limit;
}
}
