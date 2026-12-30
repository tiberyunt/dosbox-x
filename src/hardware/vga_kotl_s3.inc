/* Kotl S3 Extreme virtual register interface. GPL-2.0-or-later.
 * DWORD index at 2E0h, DWORD data at 2E4h. No interrupts or guest pointers.
 * Kept separate from the legacy S3 register file for Trio64 compatibility.
 */
static struct KotlS3State {
    uint32_t index = 0;
    uint32_t param[7] = {}; // SX, SY, DX, DY, W, H, COLOR (registers 8..14)
    uint32_t fills = 0, copies = 0, error = 0;
} kotl_s3;

static KotlS3::Surface KotlS3Surface()
{
    uint32_t bpp = 0;
    switch (vga.mode) {
        case M_LIN8: bpp = 8; break;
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
        case 1: return 0x00010000; // ABI 1.0
        case 2: return 3; // bit 0 fill, bit 1 overlap-safe SRCCOPY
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
        default:
            if (kotl_s3.index >= 8 && kotl_s3.index <= 14)
                return kotl_s3.param[kotl_s3.index - 8];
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
    if (kotl_s3.index != 15) return;
    const auto s = KotlS3Surface();
    const auto *p = kotl_s3.param;
    bool ok = false;
    if (value == 1) {
        ok = KotlS3::fill(s, p[2], p[3], p[4], p[5], p[6]);
        if (ok) ++kotl_s3.fills;
    } else if (value == 2) {
        ok = KotlS3::copy(s, p[0], p[1], p[2], p[3], p[4], p[5]);
        if (ok) ++kotl_s3.copies;
    }
    kotl_s3.error = ok ? 0 : 1;
}
static void KotlS3Setup()
{
    kotl_s3 = KotlS3State{};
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
