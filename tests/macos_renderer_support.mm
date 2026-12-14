#include "macos_renderer_support.h"
#import <Metal/Metal.h>
#include <cstdio>

bool HasMacRendererDevice(const char* test) {
    @autoreleasepool {
        NSArray<id<MTLDevice>>* devices = MTLCopyAllDevices();
        if (devices.count == 0) {
            std::printf("SKIP %s: no Metal device (GPU-less host)\n", test);
            return false;
        }
        bool has_argument_buffers_tier2 = false;
        for (id<MTLDevice> device in devices) {
            const auto tier = device.argumentBuffersSupport;
            std::printf("%s: Metal device %s, argument buffers tier %u\n", test,
                        device.name.UTF8String, static_cast<unsigned>(tier) + 1);
            has_argument_buffers_tier2 |= tier >= MTLArgumentBuffersTier2;
        }
        std::fflush(stdout);
        // The Vulkan context needs descriptor indexing through Metal argument buffers tier 2.
        // Check every GPU: a dual-GPU Intel Mac can default to an unsupported integrated device.
        if (!has_argument_buffers_tier2) {
            std::printf("SKIP %s: no argument buffers tier 2 device (required by the renderer)\n", test);
            return false;
        }
        return true;
    }
}
