/* Kotl S3 Extreme synchronous 2D engine. GPL-2.0-or-later. */
#ifndef KOTL_S3_ENGINE_H
#define KOTL_S3_ENGINE_H
#include <cstdint>
#include <cstring>
namespace KotlS3 {
constexpr uint32_t ID = 0x4c544f4b; // little-endian "KOTL"
struct Surface {
    uint8_t *pixels;
    uint32_t size, width, height, pitch, bpp;
};
// Validate the whole command before touching VRAM. Never wrap coordinates.
inline bool valid(const Surface &s, uint32_t x, uint32_t y,
                  uint32_t w, uint32_t h)
{
    const uint32_t bytes = s.bpp / 8;
    return s.pixels && (s.bpp == 8 || s.bpp == 16 || s.bpp == 24 || s.bpp == 32) &&
           s.width && s.height && w && h &&
           uint64_t(s.width) * bytes <= s.pitch &&
           uint64_t(s.pitch) * s.height <= s.size &&
           x < s.width && y < s.height && w <= s.width - x && h <= s.height - y;
}
inline bool fill(const Surface &s, uint32_t x, uint32_t y,
                 uint32_t w, uint32_t h, uint32_t color)
{
    if (!valid(s, x, y, w, h)) return false;
    const uint32_t bytes = s.bpp / 8;
    for (uint32_t row = 0; row < h; ++row) {
        uint8_t *p = s.pixels + uint64_t(y + row) * s.pitch + uint64_t(x) * bytes;
        for (uint32_t col = 0; col < w; ++col)
            for (uint32_t b = 0; b < bytes; ++b) *p++ = uint8_t(color >> (b * 8));
    }
    return true;
}
inline bool copy(const Surface &s, uint32_t sx, uint32_t sy,
                 uint32_t dx, uint32_t dy, uint32_t w, uint32_t h)
{
    if (!valid(s, sx, sy, w, h) || !valid(s, dx, dy, w, h)) return false;
    const uint32_t bytes = s.bpp / 8;
    for (uint32_t i = 0; i < h; ++i) {
        const uint32_t row = dy > sy ? h - 1 - i : i;
        std::memmove(s.pixels + uint64_t(dy + row) * s.pitch + uint64_t(dx) * bytes,
                     s.pixels + uint64_t(sy + row) * s.pitch + uint64_t(sx) * bytes,
                     size_t(w) * bytes);
    }
    return true;
}
}
#endif
