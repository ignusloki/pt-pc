#define STBI_WINDOWS_UTF8
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include "engine/assets/image_decode.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <memory>
#include <utility>

namespace pt {
namespace {

void MakeLinearTable(float (&to_linear)[256], bool srgb) {
    for (int i = 0; i < 256; ++i) {
        const float f = i / 255.0f;
        to_linear[i] = srgb ? (f <= 0.04045f ? f / 12.92f : std::pow((f + 0.055f) / 1.055f, 2.4f)) : f;
    }
}

// Writing forward also works in place: each output texel precedes the next unread source block.
template <uint32_t Channels>
void HalfPixels(const uint8_t* source, uint8_t* out, uint32_t width, uint32_t height, const float (&to_linear)[256], bool srgb) {
    const uint32_t nw = std::max(1u, width / 2), nh = std::max(1u, height / 2);
    for (uint32_t y = 0; y < nh; ++y) {
        for (uint32_t x = 0; x < nw; ++x) {
            for (uint32_t c = 0; c < Channels; ++c) {
                float sum = 0.0f;
                for (uint32_t dy = 0; dy < 2; ++dy) {
                    for (uint32_t dx = 0; dx < 2; ++dx) {
                        const uint8_t v = source[(size_t(std::min(y * 2 + dy, height - 1)) * width + std::min(x * 2 + dx, width - 1)) * Channels + c];
                        sum += c < 3 ? to_linear[v] : v / 255.0f;
                    }
                }
                float f = sum * 0.25f;
                if (srgb && c < 3) f = f <= 0.0031308f ? f * 12.92f : 1.055f * std::pow(f, 1.0f / 2.4f) - 0.055f;
                out[(size_t(y) * nw + x) * Channels + c] = static_cast<uint8_t>(std::clamp(std::lround(f * 255.0f), 0l, 255l));
            }
        }
    }
}

}

void LimitGeneratedTga(std::vector<uint8_t>& bytes, bool srgb, uint32_t max_dimension) {
    constexpr size_t header = 18;
    if (!max_dimension || bytes.size() < header || bytes[0] || bytes[1] || bytes[2] != 2) return;
    if (!((bytes[16] == 24 && bytes[17] == 0x20) || (bytes[16] == 32 && bytes[17] == 0x28))) return;
    const uint32_t channels = bytes[16] / 8;
    uint32_t width = bytes[12] | (bytes[13] << 8);
    uint32_t height = bytes[14] | (bytes[15] << 8);
    if (!width || !height || std::max(width, height) > kMaxImageDimension || std::max(width, height) <= max_dimension ||
        bytes.size() != header + size_t(width) * height * channels) return;

    // Filtering is channel-independent, so BGR(A) can stay in file order. Alpha coverage
    // is calculated later from this same first retained level by DecodeImageMips.
    float to_linear[256];
    MakeLinearTable(to_linear, srgb);
    auto* pixels = bytes.data() + header;
    while (std::max(width, height) > max_dimension) {
        if (channels == 3) HalfPixels<3>(pixels, pixels, width, height, to_linear, srgb);
        else HalfPixels<4>(pixels, pixels, width, height, to_linear, srgb);
        width = std::max(1u, width / 2);
        height = std::max(1u, height / 2);
    }
    bytes[12] = static_cast<uint8_t>(width);
    bytes[13] = static_cast<uint8_t>(width >> 8);
    bytes[14] = static_cast<uint8_t>(height);
    bytes[15] = static_cast<uint8_t>(height >> 8);
    // Resizing alone would retain the full-size allocation in the generated image cache.
    std::vector<uint8_t>(bytes.begin(), bytes.begin() + header + size_t(width) * height * channels).swap(bytes);
}

bool DecodeImageMips(std::span<const uint8_t> encoded, bool srgb, uint32_t max_dimension,
                     std::vector<std::vector<uint8_t>>& levels, uint32_t& width, uint32_t& height, std::string& error,
                     bool preserve_alpha_coverage) {
    if (max_dimension == 0 || encoded.empty() || encoded.size() > static_cast<size_t>(std::numeric_limits<int>::max())) {
        error = "invalid image size or mip limit";
        return false;
    }
    const int size = static_cast<int>(encoded.size());
    int w = 0, h = 0, channels = 0;
    if (!stbi_info_from_memory(encoded.data(), size, &w, &h, &channels)) {
        error = stbi_failure_reason() ? stbi_failure_reason() : "unrecognized image";
        return false;
    }
    if (w <= 0 || h <= 0 || w > static_cast<int>(kMaxImageDimension) || h > static_cast<int>(kMaxImageDimension)) {
        error = std::format("{} x {} is outside 1 to {} px", w, h, kMaxImageDimension);
        return false;
    }
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load_from_memory(encoded.data(), size, &w, &h, &channels, 4), stbi_image_free);
    if (!pixels) {
        error = stbi_failure_reason() ? stbi_failure_reason() : "image decode failed";
        return false;
    }
    float to_linear[256];
    MakeLinearTable(to_linear, srgb);
    width = static_cast<uint32_t>(w);
    height = static_cast<uint32_t>(h);
    levels.clear();
    while (std::max(width, height) > max_dimension) {
        HalfPixels<4>(pixels.get(), pixels.get(), width, height, to_linear, srgb);
        width = std::max(1u, width / 2);
        height = std::max(1u, height / 2);
    }
    levels.emplace_back(pixels.get(), pixels.get() + size_t(width) * height * 4);
    pixels.reset();
    constexpr float alpha_ref = 0.45f;
    double target_cov = 0.0;
    std::vector<float> unscaled_alpha;
    if (preserve_alpha_coverage) {
        const size_t n0 = size_t(width) * height;
        unscaled_alpha.resize(n0);
        size_t pass = 0;
        const std::vector<uint8_t>& base = levels[0];
        for (size_t i = 0; i < n0; ++i) {
            const float a = base[i * 4 + 3] / 255.0f;
            unscaled_alpha[i] = a;
            if (a >= alpha_ref) ++pass;
        }
        target_cov = n0 > 0 ? static_cast<double>(pass) / static_cast<double>(n0) : 0.0;
    }
    uint32_t lw = width, lh = height;
    while (lw > 1 || lh > 1) {
        const uint32_t nw = std::max(1u, lw / 2), nh = std::max(1u, lh / 2);
        std::vector<uint8_t> next(size_t(nw) * nh * 4);
        const auto& above = levels.back();
        if (preserve_alpha_coverage) {
            const size_t n_cur = size_t(nw) * nh;
            std::vector<float> next_alpha(n_cur, 0.0f);
            for (uint32_t y = 0; y < nh; ++y) {
                for (uint32_t x = 0; x < nw; ++x) {
                    float w_sum = 0.0f;
                    float rgb_w[3] = {0.0f, 0.0f, 0.0f};
                    float rgb_plain[3] = {0.0f, 0.0f, 0.0f};
                    float a_sum = 0.0f;
                    for (uint32_t dy = 0; dy < 2; ++dy) {
                        for (uint32_t dx = 0; dx < 2; ++dx) {
                            const size_t p_idx = size_t(std::min(y * 2 + dy, lh - 1)) * lw + std::min(x * 2 + dx, lw - 1);
                            const float a = unscaled_alpha[p_idx];
                            a_sum += a;
                            for (uint32_t c = 0; c < 3; ++c) {
                                const float v = to_linear[above[p_idx * 4 + c]];
                                rgb_plain[c] += v;
                                rgb_w[c] += v * a;
                            }
                            w_sum += a;
                        }
                    }
                    const size_t dst = (size_t(y) * nw + x) * 4;
                    for (uint32_t c = 0; c < 3; ++c) {
                        float f = w_sum > 1e-4f ? (rgb_w[c] / w_sum) : (rgb_plain[c] * 0.25f);
                        if (srgb) {
                            f = f <= 0.0031308f ? f * 12.92f : 1.055f * std::pow(f, 1.0f / 2.4f) - 0.055f;
                        }
                        next[dst + c] = static_cast<uint8_t>(std::clamp(std::lround(f * 255.0f), 0l, 255l));
                    }
                    next_alpha[size_t(y) * nw + x] = a_sum * 0.25f;
                }
            }
            float scale = 1.0f;
            if (target_cov > 1e-5 && target_cov < 0.999 && n_cur >= 16) {
                float lo = 0.5f, hi = 4.0f;
                for (int iter = 0; iter < 10; ++iter) {
                    const float mid = 0.5f * (lo + hi);
                    size_t pass = 0;
                    for (float a : next_alpha) {
                        if (a * mid >= alpha_ref) ++pass;
                    }
                    const double cov = static_cast<double>(pass) / static_cast<double>(n_cur);
                    if (cov < target_cov) lo = mid;
                    else hi = mid;
                }
                scale = 0.5f * (lo + hi);
            }
            for (size_t i = 0; i < n_cur; ++i) {
                const float a_out = std::clamp(next_alpha[i] * scale, 0.0f, 1.0f);
                next[i * 4 + 3] = static_cast<uint8_t>(std::clamp(std::lround(a_out * 255.0f), 0l, 255l));
            }
            unscaled_alpha = std::move(next_alpha);
        } else {
            HalfPixels<4>(above.data(), next.data(), lw, lh, to_linear, srgb);
        }
        levels.push_back(std::move(next));
        lw = nw;
        lh = nh;
    }
    return true;
}

}
