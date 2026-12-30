/* Kotl S3 Extreme Trio64-style 2D backend. GPL-3.0-or-later.
 * Included after the DWORD I/O helpers in vbe.c. Synchronous commands
 * avoid real-mode BIOS calls and CPU reads of the framebuffer for ROPs.
 */
BYTE kotl_active;
static DWORD kotl_rd(WORD reg)
{ outpd(0x2E0,(DWORD)reg);return inpd(0x2E4); }
static void kotl_wr(WORD reg,DWORD value)
{ outpd(0x2E0,(DWORD)reg);outpd(0x2E4,value); }
void kotl_probe(void)
{
    kotl_active=0;
    if (!get_ini_int("KotlAccel",1) || !g.cpu386 || g.xf || g.svga || (g.bpp!=8 && g.bpp!=15 && g.bpp!=16 && g.bpp!=24 && g.bpp!=32)) return;
    if (kotl_rd(0)!=0x4C544F4BUL || (kotl_rd(1)>>16)!=1 || (kotl_rd(2)&0x1FF)!=0x1FF ||
        kotl_rd(4)!=g.xres || kotl_rd(5)!=g.yres || kotl_rd(6)!=g.pitch ||
        kotl_rd(7)!=g.bpp || kotl_rd(19)!=g.fbofs) return;
    kotl_active=1;
}
static int kotl_ok(void)
{
    return kotl_active && g.enabled && !g.in_background && !g.shadow && !g.xf && !lut_hc && kotl_rd(19)==g.fbofs;
}
static void kotl_prepare(BYTE rop,DWORD fg,DWORD bg,WORD flags,LPGRECT clip)
{
    kotl_wr(20,rop);kotl_wr(14,fg);kotl_wr(21,bg);kotl_wr(22,flags);
    kotl_wr(23,clip?(DWORD)(LONG)clip->left:0);
    kotl_wr(24,clip?(DWORD)(LONG)clip->top:0);
    kotl_wr(25,clip?(DWORD)(LONG)clip->right:g.xres);
    kotl_wr(26,clip?(DWORD)(LONG)clip->bottom:g.yres);
    kotl_wr(27,0xFFFFFFFFUL);kotl_wr(28,0xFFFFFFFFUL);
}
static void kotl_rect_args(SHORT x,SHORT y,WORD w,WORD h)
{
    kotl_wr(10,(DWORD)(LONG)x);kotl_wr(11,(DWORD)(LONG)y);kotl_wr(12,w);kotl_wr(13,h);
}
/* Realized brushes already contain their device-aligned 8x8 pattern. */
static void kotl_brush(BYTE rop,LPPBRUSH br,LPDRAWMODE dm,BYTE transparent)
{
    BYTE row[32];WORD y,x,flags=0;DWORD fg=0,lo=0,hi=0;
    if (ROP_NEEDS_P(rop) && br) {
        if ((br->flags&PBF_SOLID) && !(br->flags&PBF_MONOPAT)) fg=pix_of(br->fg);
        else {
            SURF d;memset(&d,0,sizeof(d));d.Bpp=g.Bpp;d.screen=1;
            flags=1;
            for (y=0;y<8;y++) {
                pattern_row(row,br,dm,&d,y,0,8);
                for (x=0;x<8;x++) kotl_wr(64+y*8+x,pix_get(row+x*g.Bpp,g.Bpp));
                if (y<4) hi=(hi<<8)|br->mask[y];else lo=(lo<<8)|br->mask[y];
            }
            if (transparent && (br->flags&PBF_HATCH)) flags|=4;
        }
    }
    kotl_prepare(rop,fg,0,flags,NULL);kotl_wr(32,lo);kotl_wr(33,hi);
}
int kotl_solid(DWORD pixel,SHORT x,SHORT y,SHORT w,SHORT h,BYTE rop)
{
    if (!kotl_ok() || w<=0 || h<=0) return 0;
    kotl_prepare(rop,pixel,0,0,NULL);kotl_rect_args(x,y,w,h);kotl_wr(15,3);
    return kotl_rd(18)==0;
}
int kotl_fill(DWORD pixel,SHORT x,SHORT y,SHORT w,SHORT h)
{ return kotl_solid(pixel,x,y,w,h,0xF0); }
int kotl_pattern(SHORT x,SHORT y,SHORT w,SHORT h,BYTE rop,LPPBRUSH br,LPDRAWMODE dm,BYTE transparent)
{
    if (!kotl_ok() || w<=0 || h<=0) return 0;
    kotl_brush(rop,br,dm,transparent);kotl_rect_args(x,y,w,h);kotl_wr(15,3);
    return kotl_rd(18)==0;
}
int kotl_blt(SHORT sx,SHORT sy,SHORT dx,SHORT dy,SHORT w,SHORT h,BYTE rop,LPPBRUSH br,LPDRAWMODE dm)
{
    if (!kotl_ok() || sx<0 || sy<0 || w<=0 || h<=0) return 0;
    kotl_brush(rop,br,dm,0);kotl_wr(8,(WORD)sx);kotl_wr(9,(WORD)sy);
    kotl_rect_args(dx,dy,w,h);kotl_wr(15,4);return kotl_rd(18)==0;
}
int kotl_copy(SHORT sx,SHORT sy,SHORT dx,SHORT dy,SHORT w,SHORT h)
{ return kotl_blt(sx,sy,dx,dy,w,h,0xCC,NULL,NULL); }
int kotl_line(SHORT x,SHORT y,SHORT ex,SHORT ey,LPPPEN pen,LPDRAWMODE dm,LPGRECT clip,WORD *phase)
{
    WORD style=pen->style;
    if (!kotl_ok()) return 0;
    if (style>4) style=PS_SOLID;
    kotl_prepare(rop2_to_rop3(dm&&dm->Rop2?dm->Rop2:13),pix_of(pen->color),
                 dm?pix_of(dm->bkColor):0,(dm&&dm->bkMode==OPAQUE)?8:0,clip);
    kotl_wr(8,(DWORD)(LONG)x);kotl_wr(9,(DWORD)(LONG)y);
    kotl_wr(10,(DWORD)(LONG)ex);kotl_wr(11,(DWORD)(LONG)ey);
    kotl_wr(34,*phase);kotl_wr(35,style);kotl_wr(15,5);
    if (kotl_rd(18)) return 0;
    *phase=(WORD)kotl_rd(34);return 1;
}
static void kotl_bytes(const BYTE *data,WORD bytes)
{
    WORD i,b;kotl_wr(31,0);
    outpd(0x2E0,128);
    for (i=0;i<bytes;i+=4) {
        DWORD value=0;
        for (b=0;b<4 && i+b<bytes;b++) value|=(DWORD)data[i+b]<<(8*b);
        outpd(0x2E4,value);
    }
}
int kotl_upload_row(SHORT x,SHORT y,WORD n,const BYTE *data,BYTE rop,LPPBRUSH br,LPDRAWMODE dm)
{
    if (!kotl_ok() || !n || n>CHUNKPX) return 0;
    kotl_brush(rop,br,dm,0);kotl_rect_args(x,y,n,1);kotl_wr(29,n*g.Bpp);
    kotl_bytes(data,n*g.Bpp);kotl_wr(15,7);return kotl_rd(18)==0;
}
int kotl_mono_row(SHORT x,SHORT y,WORD n,const BYTE *bits,DWORD fg,DWORD bg,BYTE transparent,
                  BYTE rop,LPPBRUSH br,LPDRAWMODE dm)
{
    WORD i,b;DWORD value=0;
    if (!kotl_ok() || !n || n>CHUNKPX) return 0;
    kotl_brush(rop,br,dm,0);
    /* Mono expansion has independent source colours and pattern colour. */
    if (ROP_NEEDS_P(rop) && br && !(kotl_rd(22)&1)) {
        WORD j;
        DWORD pattern=pix_of(br->fg);
        for (j=0;j<64;j++) kotl_wr(64+j,pattern);
        kotl_wr(22,kotl_rd(22)|1);
    }
    kotl_wr(14,fg);kotl_wr(21,bg);
    if (transparent) kotl_wr(22,kotl_rd(22)|2);
    kotl_rect_args(x,y,n,1);kotl_wr(29,(n+7)/8);kotl_wr(31,0);
    outpd(0x2E0,128);
    /* The existing font and mono bitmap paths provide one byte per bit.
       Pack it for host-side monochrome expansion, MSB first in each byte. */
    for (i=0;i<n;i++) {
        b=i&31;
        if (bits[i]) value|=(DWORD)(0x80>>(b&7))<<((b>>3)*8);
        if (b==31 || i+1==n) {outpd(0x2E4,value);value=0;}
    }
    kotl_wr(15,6);return kotl_rd(18)==0;
}
