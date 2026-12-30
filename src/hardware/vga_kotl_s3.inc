/* Kotl S3 Extreme virtual register interface. GPL-2.0-or-later.
 * DWORD index at 2E0h, DWORD data at 2E4h. No interrupts or guest pointers.
 * Kept separate from the legacy S3 register file for Trio64 compatibility.
 */
static struct KotlS3State {
    uint32_t index = 0;
    uint32_t param[7] = {}; // SX, SY, DX, DY, W, H, COLOR (registers 8..14)
    uint32_t fills = 0, copies = 0, error = 0;
    uint32_t extra[16] = {}; // registers 20..35
    uint32_t pattern[64] = {};
    uint8_t upload[65536] = {};
    uint32_t used = 0;
    bool overflow = false;
    uint32_t lines = 0, mono = 0, uploads = 0, patterns = 0, rops = 0;
} kotl_s3;

static KotlS3::Surface KotlS3Surface()
{
    uint32_t bpp = 0;
    switch (vga.mode) {
        case M_LIN8: bpp = 8; break;
        case M_LIN15: bpp = 15; break;
        case M_LIN16: bpp = 16; break;
        case M_LIN24: bpp = 24; break;
        case M_LIN32: bpp = 32; break;
        default: break;
    }
    // Only BIOS-managed packed modes are accepted; native S3 drivers may
    // program another layout and continue using the legacy S3 engine.
    if (!CurMode || CurMode->mode < 0x100) bpp = 0;
    const uint64_t base = uint64_t(vga.config.display_start) * 4;
    if (base >= vga.mem.memsize) return {nullptr, 0, 0, 0, 0, 0};
    return {vga.mem.linear ? vga.mem.linear + base : nullptr, uint32_t(vga.mem.memsize - base),
            CurMode ? uint32_t(CurMode->swidth) : 0,
            CurMode ? uint32_t(CurMode->sheight) : 0,
            uint32_t(vga.config.scan_len) * 8, bpp};
}
static Bitu KotlS3Read(Bitu port, Bitu len)
{
    if (!kotl_s3_extreme || len != 4) return ~Bitu(0);
    if (port == 0x2e0) return kotl_s3.index;
    const auto s = KotlS3Surface();
    switch (kotl_s3.index) {
        case 0: return KotlS3::ID;
        case 1: return 0x00010001; // ABI 1.1
        case 2: return 0x1ff; // fill, copy, ROP3, patterns, lines, mono, upload, clip, masks
        case 3: return vga.mem.memsize;
        case 4: return s.width;
        case 5: return s.height;
        case 6: return s.pitch;
        case 7: return s.bpp;
        case 15: return 0; // synchronous, always idle
        case 16: return kotl_s3.fills;
        case 17: return kotl_s3.copies;
        case 18: return kotl_s3.error;
        case 19: return uint32_t(vga.config.display_start) * 4;
        case 30: return kotl_s3.used;
        case 36: return kotl_s3.lines;
        case 37: return kotl_s3.mono;
        case 38: return kotl_s3.uploads;
        case 39: return kotl_s3.patterns;
        case 40: return kotl_s3.rops;
        default:
            if (kotl_s3.index >= 8 && kotl_s3.index <= 14)
                return kotl_s3.param[kotl_s3.index - 8];
            if (kotl_s3.index >= 20 && kotl_s3.index <= 35) return kotl_s3.extra[kotl_s3.index - 20];
            if (kotl_s3.index >= 64 && kotl_s3.index < 128) return kotl_s3.pattern[kotl_s3.index - 64];
            return 0;
    }
}
static void KotlS3Write(Bitu port, Bitu value, Bitu len)
{
    if (!kotl_s3_extreme || len != 4) return;
    if (port == 0x2e0) { kotl_s3.index = uint32_t(value); return; }
    if (kotl_s3.index >= 8 && kotl_s3.index <= 14) {
        kotl_s3.param[kotl_s3.index - 8] = uint32_t(value);
        return;
    }
    if (kotl_s3.index == 31) {
        kotl_s3.used = 0; kotl_s3.overflow = false; return;
    }
    if (kotl_s3.index == 128) {
        if (kotl_s3.used > sizeof(kotl_s3.upload) - 4) { kotl_s3.overflow = true; return; }
        for (unsigned b = 0; b < 4; ++b) kotl_s3.upload[kotl_s3.used++] = uint8_t(value >> (b * 8));
        return;
    }
    if (kotl_s3.index >= 20 && kotl_s3.index <= 35) {
        kotl_s3.extra[kotl_s3.index - 20] = uint32_t(value); return;
    }
    if (kotl_s3.index >= 64 && kotl_s3.index < 128) {
        kotl_s3.pattern[kotl_s3.index - 64] = uint32_t(value); return;
    }
    if (kotl_s3.index != 15) return;
    const auto s = KotlS3Surface();
    const auto *p = kotl_s3.param;
    bool ok = false;
    const auto *e = kotl_s3.extra;
    KotlS3::Raster r;
    r.rop = uint8_t(e[0]); r.foreground = p[6]; r.background = e[1];
    r.left = int32_t(e[3]); r.top = int32_t(e[4]); r.right = int32_t(e[5]); r.bottom = int32_t(e[6]);
    r.write_mask = e[7]; r.read_mask = e[8];
    r.pattern = (e[2] & 1) ? kotl_s3.pattern : nullptr;
    r.mono_transparent = (e[2] & 2) != 0;
    r.pattern_transparent = (e[2] & 4) != 0;
    r.pattern_mask = (uint64_t(e[13]) << 32) | e[12];
    if (value == 1) {
        ok = KotlS3::fill(s, p[2], p[3], p[4], p[5], p[6]);
        if (ok) ++kotl_s3.fills;
    } else if (value == 2) {
        ok = KotlS3::copy(s, p[0], p[1], p[2], p[3], p[4], p[5]);
        if (ok) ++kotl_s3.copies;
    }
    if (value == 3) {
        ok = KotlS3::rectangle(s, r, int32_t(p[2]), int32_t(p[3]), p[4], p[5]);
        if (ok) ++kotl_s3.fills;
    } else if (value == 4) {
        ok = KotlS3::blit(s, r, p[0], p[1], p[2], p[3], p[4], p[5]);
        if (ok) ++kotl_s3.copies;
    } else if (value == 5) {
        ok = KotlS3::line(s, r, int32_t(p[0]), int32_t(p[1]), int32_t(p[2]), int32_t(p[3]),
                          e[15], kotl_s3.extra[14], (e[2] & 8) != 0);
        if (ok) ++kotl_s3.lines;
    } else if (value == 6 && !kotl_s3.overflow) {
        ok = KotlS3::mono(s, r, int32_t(p[2]), int32_t(p[3]), p[4], p[5],
                          kotl_s3.upload, kotl_s3.used, e[9]);
        if (ok) ++kotl_s3.mono;
    } else if (value == 7 && !kotl_s3.overflow) {
        ok = KotlS3::upload(s, r, int32_t(p[2]), int32_t(p[3]), p[4], p[5],
                            kotl_s3.upload, kotl_s3.used, e[9]);
        if (ok) ++kotl_s3.uploads;
    }
    if (ok && value >= 3 && value <= 7) {
        ++kotl_s3.rops;
        if (r.pattern) ++kotl_s3.patterns;
    }
    kotl_s3.error = ok ? 0 : 1;
}
static void KotlS3Setup()
{
    kotl_s3 = KotlS3State{};
    kotl_s3.extra[5] = kotl_s3.extra[6] = 65535;
    kotl_s3.extra[7] = kotl_s3.extra[8] = ~uint32_t(0);
    kotl_s3.extra[12] = kotl_s3.extra[13] = ~uint32_t(0);
    // Remove old handlers when machine is changed at runtime.
    IO_FreeReadHandler(0x2e0, IO_MD, 1);
    IO_FreeWriteHandler(0x2e0, IO_MD, 1);
    IO_FreeReadHandler(0x2e4, IO_MD, 1);
    IO_FreeWriteHandler(0x2e4, IO_MD, 1);
    if (!kotl_s3_extreme) return;
    IO_RegisterReadHandler(0x2e0, KotlS3Read, IO_MD, 1);
    IO_RegisterReadHandler(0x2e4, KotlS3Read, IO_MD, 1);
    IO_RegisterWriteHandler(0x2e0, KotlS3Write, IO_MD, 1);
    IO_RegisterWriteHandler(0x2e4, KotlS3Write, IO_MD, 1);
}
