/* Kotl S3 Extreme synchronous 2D engine. GPL-2.0-or-later. */
#ifndef KOTL_S3_ENGINE_H
#define KOTL_S3_ENGINE_H
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <cstdlib>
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
    const uint32_t bytes = ((s.bpp + 7) / 8);
    return s.pixels && (s.bpp == 8 || s.bpp == 15 || s.bpp == 16 || s.bpp == 24 || s.bpp == 32) &&
           s.width && s.height && w && h &&
           uint64_t(s.width) * bytes <= s.pitch &&
           uint64_t(s.pitch) * s.height <= s.size &&
           x < s.width && y < s.height && w <= s.width - x && h <= s.height - y;
}
inline bool fill(const Surface &s, uint32_t x, uint32_t y,
                 uint32_t w, uint32_t h, uint32_t color)
{
    if (!valid(s, x, y, w, h)) return false;
    const uint32_t bytes = ((s.bpp + 7) / 8);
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
    const uint32_t bytes = ((s.bpp + 7) / 8);
    for (uint32_t i = 0; i < h; ++i) {
        const uint32_t row = dy > sy ? h - 1 - i : i;
        std::memmove(s.pixels + uint64_t(dy + row) * s.pitch + uint64_t(dx) * bytes,
                     s.pixels + uint64_t(sy + row) * s.pitch + uint64_t(sx) * bytes,
                     size_t(w) * bytes);
    }
    return true;
}
// The drawing operations below provide the Trio64-style 2D primitives used
// by the Win16 driver. Clip right/bottom and line endpoints are exclusive.
struct Raster {
    uint8_t rop = 0xf0;
    uint32_t foreground = 0, background = 0;
    uint32_t write_mask = ~uint32_t(0), read_mask = ~uint32_t(0);
    int32_t left = 0, top = 0, right = 65535, bottom = 65535;
    const uint32_t *pattern = nullptr; // 8x8, already aligned to device origin
    uint64_t pattern_mask = ~uint64_t(0);
    bool pattern_transparent = false, mono_transparent = false;
};
inline uint32_t pixel(const Surface &s, uint32_t x, uint32_t y)
{
    const auto *p = s.pixels + size_t(y) * s.pitch + size_t(x) * (((s.bpp + 7) / 8));
    uint32_t value = 0;
    for (uint32_t b = 0; b < ((s.bpp + 7) / 8); ++b) value |= uint32_t(p[b]) << (8 * b);
    return value;
}
inline uint32_t rop3(uint8_t rop, uint32_t p, uint32_t src, uint32_t d)
{
    switch (rop) {
        case 0x00: return 0;
        case 0xff: return ~uint32_t(0);
        case 0xf0: return p;
        case 0xcc: return src;
        case 0xaa: return d;
        case 0x55: return ~d;
        case 0x5a: return p ^ d;
        case 0x66: return src ^ d;
        case 0x88: return src & d;
        case 0xee: return src | d;
        default: break;
    }
    uint32_t result = 0;
    for (unsigned i = 0; i < 8; ++i)
        if (rop & (1u << i))
            result |= (i & 4 ? p : ~p) & (i & 2 ? src : ~src) & (i & 1 ? d : ~d);
    return result;
}
inline bool surface_valid(const Surface &s)
{
    return s.width <= 65535 && s.height <= 65535 && valid(s, 0, 0, s.width, s.height);
}
inline bool clipped(const Surface &s, const Raster &r, int32_t x, int32_t y)
{
    return x < 0 || y < 0 || uint32_t(x) >= s.width || uint32_t(y) >= s.height ||
           x < r.left || y < r.top || x >= r.right || y >= r.bottom;
}
inline void paint(const Surface &s, const Raster &r, int32_t x, int32_t y,
                  uint32_t src, uint32_t pen)
{
    if (clipped(s, r, x, y)) return;
    const unsigned i = (uint32_t(y) & 7) * 8 + (uint32_t(x) & 7);
    if (r.pattern && r.pattern_transparent && !(r.pattern_mask & (uint64_t(1) << (63 - i)))) return;
    const uint32_t p = r.pattern ? r.pattern[i] : pen;
    const uint32_t d = pixel(s, uint32_t(x), uint32_t(y));
    const uint32_t v = (d & ~r.write_mask) | (rop3(r.rop, p, src & r.read_mask, d) & r.write_mask);
    auto *out = s.pixels + size_t(y) * s.pitch + size_t(x) * (((s.bpp + 7) / 8));
    for (uint32_t b = 0; b < ((s.bpp + 7) / 8); ++b) out[b] = uint8_t(v >> (8 * b));
}
inline bool rect_valid(int32_t x, int32_t y, uint32_t w, uint32_t h)
{
    return x >= -32768 && x <= 32767 && y >= -32768 && y <= 32767 &&
           w && w <= 65535 && h && h <= 65535;
}
inline bool rectangle(const Surface &s, const Raster &r, int32_t x, int32_t y,
                      uint32_t w, uint32_t h)
{
    if (!surface_valid(s) || !rect_valid(x, y, w, h)) return false;
    const int32_t l = std::max(std::max(x, r.left), int32_t(0));
    const int32_t t = std::max(std::max(y, r.top), int32_t(0));
    const int32_t rr = std::min(std::min(x + int32_t(w), r.right), int32_t(s.width));
    const int32_t bb = std::min(std::min(y + int32_t(h), r.bottom), int32_t(s.height));
    for (int32_t yy = t; yy < bb; ++yy)
        for (int32_t xx = l; xx < rr; ++xx) paint(s, r, xx, yy, 0, r.foreground);
    return true;
}
inline bool blit(const Surface &s, const Raster &r, uint32_t sx, uint32_t sy,
                 uint32_t dx, uint32_t dy, uint32_t w, uint32_t h)
{
    if (!valid(s, sx, sy, w, h) || !valid(s, dx, dy, w, h)) return false;
    for (uint32_t i = 0; i < h; ++i) {
        const uint32_t row = dy > sy ? h - 1 - i : i;
        for (uint32_t j = 0; j < w; ++j) {
            const uint32_t col = dy == sy && dx > sx ? w - 1 - j : j;
            const uint32_t value = pixel(s, sx + col, sy + row);
            paint(s, r, int32_t(dx + col), int32_t(dy + row), value, r.foreground);
        }
    }
    return true;
}
inline bool line(const Surface &s, const Raster &r, int32_t x, int32_t y,
                 int32_t end_x, int32_t end_y, uint32_t style, uint32_t &phase, bool opaque)
{
    if (!surface_valid(s) || !rect_valid(x, y, 1, 1) ||
        !rect_valid(end_x, end_y, 1, 1) || style > 4) return false;
    static const uint8_t runs[5][6] = {{0}, {18,6,0}, {3,3,0}, {9,6,3,6,0}, {9,3,3,3,3,3}};
    const int32_t dx = std::abs(end_x - x), dy = std::abs(end_y - y);
    const int32_t step_x = x < end_x ? 1 : -1, step_y = y < end_y ? 1 : -1;
    int32_t err = (dx > dy ? dx : -dy) / 2;
    const int32_t n = std::max(dx, dy);
    uint32_t total = 0;
    if (style) for (unsigned i = 0; i < 6; ++i) total += runs[style][i];
    for (int32_t i = 0; i < n; ++i) {
        bool on = true;
        if (style) {
            uint32_t p = phase % total;
            for (unsigned k = 0; k < 6 && runs[style][k]; ++k) {
                if (p < runs[style][k]) { on = !(k & 1); break; }
                p -= runs[style][k];
            }
            phase = (phase + 1) & 0xffff;
        }
        if (on || opaque) paint(s, r, x, y, 0, on ? r.foreground : r.background);
        const int32_t e = err;
        if (e > -dx) { err -= dy; x += step_x; }
        if (e < dy) { err += dx; y += step_y; }
    }
    return true;
}
inline bool upload_valid(uint32_t w, uint32_t h, uint32_t stride, uint32_t row_bytes, size_t size)
{
    return w && h && stride >= row_bytes && uint64_t(h - 1) * stride + row_bytes <= size;
}
inline bool mono(const Surface &s, const Raster &r, int32_t x, int32_t y,
                 uint32_t w, uint32_t h, const uint8_t *data, size_t size, uint32_t stride)
{
    if (!surface_valid(s) || !rect_valid(x, y, w, h) || !data ||
        !upload_valid(w, h, stride, (w + 7) / 8, size)) return false;
    for (uint32_t row = 0; row < h; ++row)
        for (uint32_t col = 0; col < w; ++col) {
            const bool bit = (data[size_t(row) * stride + col / 8] & (0x80 >> (col & 7))) != 0;
            if (bit || !r.mono_transparent)
                paint(s, r, x + int32_t(col), y + int32_t(row),
                      bit ? r.foreground : r.background, r.foreground);
        }
    return true;
}
inline bool upload(const Surface &s, const Raster &r, int32_t x, int32_t y,
                   uint32_t w, uint32_t h, const uint8_t *data, size_t size, uint32_t stride)
{
    const uint32_t bytes = ((s.bpp + 7) / 8);
    if (!surface_valid(s) || !rect_valid(x, y, w, h) || !data ||
        !upload_valid(w, h, stride, w * bytes, size)) return false;
    for (uint32_t row = 0; row < h; ++row)
        for (uint32_t col = 0; col < w; ++col) {
            const auto *p = data + size_t(row) * stride + size_t(col) * bytes;
            uint32_t v = 0;
            for (uint32_t b = 0; b < bytes; ++b) v |= uint32_t(p[b]) << (8 * b);
            paint(s, r, x + int32_t(col), y + int32_t(row), v, r.foreground);
        }
    return true;
}
}
#endif
