/* Kotl S3 Extreme acceleration backend. GPL-3.0-or-later.
 * Included after the DWORD I/O helpers in vbe.c. No real-mode BIOS calls
 * are used for rendering. The generic WINVBE code handles other GDI ops.
 */
BYTE kotl_active;
static DWORD kotl_rd(WORD reg)
{
    outpd(0x2E0, (DWORD)reg);
    return inpd(0x2E4);
}
static void kotl_wr(WORD reg, DWORD value)
{
    outpd(0x2E0, (DWORD)reg);
    outpd(0x2E4, value);
}
void kotl_probe(void)
{
    kotl_active = 0;
    if (!g.cpu386 || g.xf || g.svga || (g.bpp != 24 && g.bpp != 32)) return;
    if (kotl_rd(0) != 0x4C544F4BUL || kotl_rd(1) != 0x00010000UL ||
        (kotl_rd(2) & 3) != 3 || kotl_rd(4) != g.xres || kotl_rd(5) != g.yres ||
        kotl_rd(6) != g.pitch || kotl_rd(7) != g.bpp || kotl_rd(19) != g.fbofs) return;
    kotl_active = 1;
}
static int kotl_ok(void)
{
    return kotl_active && g.enabled && !g.in_background && !g.shadow && !g.xf && !lut_hc && kotl_rd(19) == g.fbofs;
}
int kotl_fill(DWORD pixel, SHORT x, SHORT y, SHORT w, SHORT h)
{
    if (!kotl_ok() || x < 0 || y < 0 || w <= 0 || h <= 0) return 0;
    kotl_wr(10, (WORD)x); kotl_wr(11, (WORD)y);
    kotl_wr(12, (WORD)w); kotl_wr(13, (WORD)h);
    kotl_wr(14, pixel); kotl_wr(15, 1);
    return kotl_rd(18) == 0;
}
int kotl_copy(SHORT sx, SHORT sy, SHORT dx, SHORT dy, SHORT w, SHORT h)
{
    if (!kotl_ok() || sx < 0 || sy < 0 || dx < 0 || dy < 0 || w <= 0 || h <= 0) return 0;
    kotl_wr(8, (WORD)sx); kotl_wr(9, (WORD)sy);
    kotl_wr(10, (WORD)dx); kotl_wr(11, (WORD)dy);
    kotl_wr(12, (WORD)w); kotl_wr(13, (WORD)h);
    kotl_wr(15, 2);
    return kotl_rd(18) == 0;
}
