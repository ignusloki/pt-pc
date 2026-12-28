#include "engine/platform/ios_memory.h"
#include "engine/assets/ftex.h"
#include "engine/assets/image_decode.h"
#include "engine/fs/mods.h"
#include "engine/render/bc_decode.h"
#include "engine/render/gpu/gpu_vk_native.h"
#include "engine/render/texture_manager.h"
#include <stb_image_write.h>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>

// Compare the capped PNG chain against the corresponding levels of the full RGBA8 chain.
// Odd and one-dimensional inputs exercise the in-place reduction used for large model textures.
static void CheckModelImage(uint32_t width, uint32_t height, uint32_t limit, bool srgb) {
    std::vector<uint8_t> pixels(size_t(width) * height * 4);
    for (size_t i = 0; i < pixels.size(); ++i) pixels[i] = static_cast<uint8_t>((i * 37) ^ (i >> 5));
    std::vector<uint8_t> png;
    const auto write = [](void* context, void* data, int len) {
        auto& bytes = *static_cast<std::vector<uint8_t>*>(context);
        const auto* chunk = static_cast<const uint8_t*>(data);
        bytes.insert(bytes.end(), chunk, chunk + len);
    };
    assert(stbi_write_png_to_func(write, &png, width, height, 4, pixels.data(), width * 4));
    std::vector<std::vector<uint8_t>> full, capped;
    uint32_t w = 0, h = 0;
    std::string error;
    assert(pt::DecodeImageMips(png, srgb, pt::kMaxImageDimension, full, w, h, error));
    assert(w == width && h == height && full.front() == pixels);
    assert(pt::DecodeImageMips(png, srgb, limit, capped, w, h, error));
    size_t skipped = 0;
    while (std::max(width, height) > limit) {
        width = std::max(1u, width / 2);
        height = std::max(1u, height / 2);
        ++skipped;
    }
    assert(w == width && h == height && capped.back().size() == 4);
    assert(std::equal(capped.begin(), capped.end(), full.begin() + skipped, full.end()));
    if (limit == pt::IosTextureLimit()) {
        // Compressed PNGs bypass the TGA cache filter. The async path must
        // enforce its own ceiling even when VRAM appears plentiful.
        for (const bool concept_image : {false, true}) {
            std::string stem = concept_image ? "/Assets/concept/fixture" : "/Assets/other/fixture";
            stem += srgb ? "_srgb" : "_nrm";
            pt::mods::RegisterGenerated(stem + ".png", png);
            pt::TextureManager::DecodedModImage image;
            assert(pt::TextureManager::DecodeModImageAsync(stem, image));
            const uint32_t cap = concept_image ? pt::IosDetailTextureLimit() : limit;
            assert(image.srgb == srgb && std::max(image.width, image.height) <= cap);
            assert(image.levels.size() == capped.size() - (cap < limit && std::max(width, height) > cap ? 1 : 0));
            assert(std::equal(image.levels.rbegin(), image.levels.rend(), capped.rbegin()));
        }
    }
}

// RestorePicture emits 24- and 32-bit top-down TGAs. The GLB material loader
// also creates alpha-coverage aliases by reading back the generated albedo.
static void CheckConceptImage(uint32_t limit, uint32_t channels, bool srgb) {
    constexpr uint32_t width = 2049, height = 65;
    std::vector<uint8_t> tga(18 + width * height * channels);
    tga[2] = 2;
    tga[12] = width & 255;
    tga[13] = width >> 8;
    tga[14] = height;
    tga[16] = static_cast<uint8_t>(channels * 8);
    tga[17] = channels == 4 ? 0x28 : 0x20;
    for (size_t i = 18; i < tga.size(); ++i) tga[i] = static_cast<uint8_t>((i * 13) ^ (i >> 7));

    std::string stem = srgb ? "/Assets/concept/door_gltf_image0_srgb" : "/Assets/concept/door_gltf_image1_nrm";
    pt::mods::RegisterGenerated(stem + ".png", tga);
    auto stored = pt::mods::ReadOverride(stem + ".png");
    assert(stored && stored->size() < tga.size());
    const bool coverage = srgb && channels == 4;
    if (coverage) {
        stem += "_acov";
        pt::mods::RegisterGenerated(stem + ".png", *stored);
        assert(pt::mods::ReadOverride(stem + ".png") == stored);
    }

    std::vector<std::vector<uint8_t>> expected, actual;
    uint32_t w, h, cw, ch;
    std::string error;
    assert(pt::DecodeImageMips(tga, srgb, limit, expected, w, h, error, coverage));
    assert(stored->size() == 18 + size_t(w) * h * channels);
    assert(pt::DecodeImageMips(*stored, srgb, limit, actual, cw, ch, error, coverage));
    assert(cw == w && ch == h && actual == expected);

    pt::mods::RegisterGenerated("/Assets/other/door_srgb.png", tga);
    assert(pt::mods::ReadOverride("/Assets/other/door_srgb.png") == tga);
    tga.pop_back();
    pt::mods::RegisterGenerated(stem + ".png", tga);
    assert(pt::mods::ReadOverride(stem + ".png") == tga);
}

// TGS door and ending pictures use these 2K originals as inputs to a CPU reconstruction.
static void CheckConceptSources(const pt::QarArchive& qar, uint32_t limit) {
    for (const char* path : {
             "/Assets/sh/environ/object/shsb/house/shsb_hous001/sourceimages/shsb_hous001_w8_nrm",
             "/Assets/sh/environ/object/shsb/house/shsb_hous001/sourceimages/shsb_hous001_wf_bsm"}) {
        pt::FtexTexture source;
        assert(pt::LoadFtex(qar, path, source, pt::FtexMips::SourceBaseOnly));
        assert(source.width == 2048 && source.height == 2048 && source.mip_count > 1);
        std::vector<uint8_t> pixels;
        assert(pt::DecodeFtexLevel(source, 0, pixels));
        assert(pixels.size() == size_t(source.width) * source.height * 4);
        for (size_t i = 1; i < source.mips.size(); ++i) assert(source.mips[i].empty());

        // The same file must still respect the upload budget when used by the renderer.
        pt::FtexTexture runtime;
        assert(pt::LoadFtex(qar, path, runtime));
        assert(!pt::DecodeFtexLevel(runtime, 0, pixels));
        uint32_t first = 0;
        while (first < runtime.mip_count && runtime.mips[first].empty()) ++first;
        const uint32_t expected = std::string_view(path).ends_with("_nrm") && limit == 512 ? 256u : limit;
        assert(first < runtime.mip_count && runtime.MipWidth(first) == expected && runtime.MipHeight(first) == expected);
    }
}

int main(int argc, char** argv) {
    assert(pt::IosTextureLimitForMemory(0) == 512);
    assert(pt::IosTextureLimitForMemory(3662ull * 1048576) == 512);
    assert(pt::IosTextureLimitForMemory(4ull * 1024 * 1048576) == 512);
    assert(pt::IosTextureLimitForMemory(4ull * 1024 * 1048576 + 1) == 1024);
    assert(pt::IosTextureLimitForMemory(8ull * 1024 * 1048576) == 1024);
    if (argc != 3) return 2;
    const uint32_t limit = static_cast<uint32_t>(std::atoi(argv[2]));
    assert(pt::IosTextureLimit() == limit);
    const uint32_t detail = limit == 512 ? 256u : limit;
    assert(pt::IosDetailTextureLimit() == detail);
    for (bool srgb : {false, true}) {
        CheckModelImage(2048, 1024, limit, srgb);
        CheckModelImage(1, 1025, limit, srgb);
        CheckModelImage(5, 3, 1, srgb);
        CheckConceptImage(detail, 3, srgb);
        CheckConceptImage(detail, 4, srgb);
    }
    pt::QarArchive qar;
    assert(qar.Open(std::filesystem::path(argv[1]) / "texture.qar"));
    CheckConceptSources(qar, limit);
    for (const char* path : {
             "/Assets/sh/environ/object/shsb/telephone/shsb_tlph001/sourceimages/shsb_tlph001_bsm",
             "/Assets/sh/environ/object/shsb/telephone/shsb_tlph001/sourceimages/shsb_tlph001_nrm",
             "/Assets/sh/environ/object/shsb/telephone/shsb_tlph001/sourceimages/shsb_tlph001_srm"}) {
        pt::FtexTexture texture;
        assert(pt::LoadFtex(qar, path, texture));
        assert(texture.width >= 1024 && texture.width == texture.height);
        uint32_t first = 0;
        while (first < texture.mip_count && texture.mips[first].empty()) ++first;
        const auto expected = std::string_view(path).ends_with("_bsm") ? limit : detail;
        assert(first < texture.mip_count && texture.MipWidth(first) == expected && texture.MipHeight(first) == expected);
        std::vector<pt::TextureMip> levels;
        for (uint32_t i = first; i < texture.mip_count; ++i)
            levels.push_back({texture.MipWidth(i), texture.MipHeight(i), texture.mips[i]});
        std::vector<std::vector<uint8_t>> decoded;
        std::vector<pt::TextureMip> output;
        VkFormat format = pt::gpu::vk::Native(texture.Format());
        assert(pt::DecodeBcLevels(format, levels, decoded, output));
        size_t bytes = 0;
        for (const auto& level : decoded) bytes += level.size();
        assert(decoded[0].size() == size_t(expected) * expected * 4);
        assert(output.back().width == texture.MipWidth(texture.mip_count - 1));
        assert(output.back().height == texture.MipHeight(texture.mip_count - 1));
        std::printf("%s: %ux%u, %zu levels, %zu decoded bytes\n", path, expected, expected, output.size(), bytes);
    }
}
