/* Win3.1 GDI drawing comparison; use only in an isolated test copy.
 * Exits Windows after writing ACCEL.TXT and a banded RGB image ACCEL.BIN.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <conio.h>
typedef unsigned long U32;
static void out32(unsigned short port,U32 v);
#pragma aux out32 = "mov ax,cx" "shl eax,16" "mov ax,bx" "out dx,eax" parm [dx] [cx bx] modify [ax];
static U32 in32(unsigned short port);
#pragma aux in32 = "in eax,dx" "mov edx,eax" "shr edx,16" parm [dx] value [dx ax];
static U32 rd(unsigned short i){out32(0x2e0,i);return in32(0x2e4);}
static void colorfill(HDC dc,int x,int y,int w,int h,COLORREF color)
{HBRUSH b=CreateSolidBrush(color),old=SelectObject(dc,b);PatBlt(dc,x,y,w,h,PATCOPY);SelectObject(dc,old);DeleteObject(b);}
static void draw(HDC dc)
{
 int i,j,x,y;HBRUSH b,oldb;HPEN p,oldp;HFONT f,oldf;HDC mem;HBITMAP bm,oldbm,mono;RECT clip;POINT poly[4];
 static DWORD ops[]={SRCCOPY,NOTSRCCOPY,SRCINVERT,SRCAND,SRCPAINT,MERGEPAINT,SRCERASE,NOTSRCERASE,
                     MERGECOPY,PATPAINT,0x00B8074AUL,0x00E20746UL,BLACKNESS,WHITENESS};
 static WORD mask[16]={0xAA55,0x55AA,0x0FF0,0xF00F,0xAA55,0x55AA,0x0FF0,0xF00F,
                       0xAA55,0x55AA,0x0FF0,0xF00F,0xAA55,0x55AA,0x0FF0,0xF00F};
 colorfill(dc,64,64,768,576,RGB(192,192,192));
 for(i=0;i<16;i++)colorfill(dc,64+i*16,64,16,96,RGB(i*15,255-i*11,i*7));
 b=CreateSolidBrush(RGB(0x35,0x8A,0xCD));oldb=SelectObject(dc,b);
 for(i=0;i<14;i++)BitBlt(dc,64+(i%7)*36,176+(i/7)*36,32,32,dc,96,80,ops[i]);
 SelectObject(dc,oldb);DeleteObject(b);
 /* Overlap in both directions, including source/destination ROP mixing. */
 BitBlt(dc,80,80,160,40,dc,64,64,SRCINVERT);BitBlt(dc,64,120,160,32,dc,80,104,SRCCOPY);
 mem=CreateCompatibleDC(dc);bm=CreateCompatibleBitmap(dc,16,16);oldbm=SelectObject(mem,bm);
 for(y=0;y<16;y++)for(x=0;x<16;x++)SetPixel(mem,x,y,RGB(x*15,y*15,(x^y)*15));
 for(i=0;i<14;i++)BitBlt(dc,352+(i%7)*24,64+(i/7)*24,16,16,mem,0,0,ops[i]);
 SelectObject(mem,oldbm);DeleteObject(bm);
 mono=CreateBitmap(16,16,1,1,mask);oldbm=SelectObject(mem,mono);
 SetTextColor(dc,RGB(250,80,20));SetBkColor(dc,RGB(10,40,220));
 b=CreateSolidBrush(RGB(90,180,60));oldb=SelectObject(dc,b);
 for(i=0;i<14;i++)BitBlt(dc,352+(i%7)*24,128+(i/7)*24,16,16,mem,0,0,ops[i]);
 SelectObject(dc,oldb);DeleteObject(b);SelectObject(mem,oldbm);
 /* 8x8 monochrome and native-colour patterns, device-aligned origins. */
 b=CreatePatternBrush(mono);oldb=SelectObject(dc,b);SetBrushOrg(dc,3,5);
 PatBlt(dc,352,192,96,56,PATCOPY);PatBlt(dc,400,200,112,48,PATINVERT);
 SelectObject(dc,oldb);DeleteObject(b);DeleteObject(mono);
 bm=CreateCompatibleBitmap(dc,8,8);oldbm=SelectObject(mem,bm);
 for(y=0;y<8;y++)for(x=0;x<8;x++)SetPixel(mem,x,y,RGB(x*31,y*31,(x+y)*15));
 b=CreatePatternBrush(bm);oldb=SelectObject(dc,b);PatBlt(dc,536,64,112,88,PATCOPY);
 SelectObject(dc,oldb);DeleteObject(b);SelectObject(mem,oldbm);DeleteObject(bm);DeleteDC(mem);SetBrushOrg(dc,0,0);
 for(i=0;i<6;i++) {
  b=CreateHatchBrush(i,RGB(20,40,190));oldb=SelectObject(dc,b);
  SetBkMode(dc,(i&1)?TRANSPARENT:OPAQUE);SetBkColor(dc,RGB(230,220,60));
  Rectangle(dc,536+(i%3)*80,176+(i/3)*40,608+(i%3)*80,208+(i/3)*40);
  SelectObject(dc,oldb);DeleteObject(b);
 }
 /* All ROP2 pen mixes and all five line styles, in different octants. */
 SetBkMode(dc,TRANSPARENT);
 for(i=1;i<=16;i++) {
  SetROP2(dc,i);p=CreatePen(PS_SOLID,1,RGB(30,170,230));oldp=SelectObject(dc,p);
  x=80+((i-1)%8)*88;y=280+((i-1)/8)*70;
  MoveTo(dc,x,y);LineTo(dc,x+65,y+45);MoveTo(dc,x+65,y);LineTo(dc,x,y+45);
  MoveTo(dc,x+32,y+55);LineTo(dc,x+32,y-8);SelectObject(dc,oldp);DeleteObject(p);
 }
 SetROP2(dc,R2_COPYPEN);
 for(i=0;i<5;i++) {
  p=CreatePen(i,1,RGB(180,20,60));oldp=SelectObject(dc,p);SetBkMode(dc,(i&1)?OPAQUE:TRANSPARENT);
  SetBkColor(dc,RGB(220,240,40));MoveTo(dc,80,430+i*10);LineTo(dc,300,430+i*10);
  MoveTo(dc,320,430+i*10);LineTo(dc,530,460-i*8);SelectObject(dc,oldp);DeleteObject(p);
 }
 SaveDC(dc);IntersectClipRect(dc,560,418,700,492);
 p=CreatePen(PS_DASH,1,RGB(0,0,0));oldp=SelectObject(dc,p);
 MoveTo(dc,525,400);LineTo(dc,740,510);MoveTo(dc,720,400);LineTo(dc,520,510);
 SelectObject(dc,oldp);DeleteObject(p);RestoreDC(dc,-1);
 p=CreatePen(PS_SOLID,5,RGB(50,130,50));oldp=SelectObject(dc,p);MoveTo(dc,730,420);LineTo(dc,780,490);
 SelectObject(dc,oldp);DeleteObject(p);
 /* Raster font text, TrueType glyphs, opaque and clipped text output. */
 SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(5,15,120));oldf=SelectObject(dc,GetStockObject(SYSTEM_FONT));
 TextOut(dc,80,510,"Kotl S3 Extreme: raster text 0123456789",39);
 SelectObject(dc,GetStockObject(OEM_FIXED_FONT));SetBkMode(dc,OPAQUE);SetBkColor(dc,RGB(250,250,250));
 TextOut(dc,80,534,"Fixed font: ABCDEFG abcdefg",26);
 f=CreateFont(26,0,0,0,FW_BOLD,0,0,0,ANSI_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,VARIABLE_PITCH,"Arial");
 SelectObject(dc,f);SetRect(&clip,400,510,760,550);SetTextColor(dc,RGB(120,10,140));
 ExtTextOut(dc,380,508,ETO_CLIPPED|ETO_OPAQUE,&clip,"TrueType clipped text - 1080p",28,0);
 SelectObject(dc,oldf);DeleteObject(f);
 b=CreateHatchBrush(HS_DIAGCROSS,RGB(60,40,190));oldb=SelectObject(dc,b);SetBkMode(dc,TRANSPARENT);
 poly[0].x=580;poly[0].y=562;poly[1].x=780;poly[1].y=568;poly[2].x=740;poly[2].y=620;poly[3].x=600;poly[3].y=615;
 Polygon(dc,poly,4);SelectObject(dc,oldb);DeleteObject(b);
}
static int capture(HDC dc)
{
 HDC mem=CreateCompatibleDC(dc);HBITMAP bm=CreateCompatibleBitmap(dc,768,8),old=SelectObject(mem,bm);
 HANDLE alloc=GlobalAlloc(GMEM_MOVEABLE,768UL*8*3);LPSTR bits=GlobalLock(alloc);BITMAPINFO info;FILE *f=fopen("C:\\ACCEL.BIN","wb");int y,ok=1;
 memset(&info,0,sizeof(info));info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=768;
 info.bmiHeader.biHeight=8;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=24;info.bmiHeader.biCompression=BI_RGB;
 for(y=0;y<576;y+=8) {
  BitBlt(mem,0,0,768,8,dc,64,64+y,SRCCOPY);
  if(GetDIBits(mem,bm,0,8,bits,&info,DIB_RGB_COLORS)!=8){ok=0;break;}
  if(fwrite(bits,1,768*8*3,f)!=768*8*3){ok=0;break;}
 }
 fclose(f);SelectObject(mem,old);DeleteObject(bm);DeleteDC(mem);GlobalUnlock(alloc);GlobalFree(alloc);return ok;
}
int PASCAL WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cmd,int show)
{
 HDC dc=GetDC(0);FILE *f=fopen("C:\\ACCEL.TXT","w");U32 start[7],end[7];int i,ok,enabled;
 static WORD regs[]={16,17,36,37,38,39,40};
 (void)hi;(void)hp;(void)cmd;(void)show;
 enabled=GetPrivateProfileInt("WINVBE","KotlAccel",1,"SYSTEM.INI");
 fprintf(f,"GDI drawing test: %dx%dx%d acceleration=%d ABI=%08lx\n",GetDeviceCaps(dc,HORZRES),GetDeviceCaps(dc,VERTRES),GetDeviceCaps(dc,BITSPIXEL),enabled,rd(1));
 for(i=0;i<7;i++)start[i]=rd(regs[i]);draw(dc);for(i=0;i<7;i++)end[i]=rd(regs[i])-start[i];
 ok=capture(dc);
 fprintf(f,"fills=%lu blits=%lu lines=%lu mono=%lu uploads=%lu patterns=%lu raster_ops=%lu\n",end[0],end[1],end[2],end[3],end[4],end[5],end[6]);
 if(enabled)for(i=0;i<7;i++)if(!end[i])ok=0;
 fprintf(f,"capture=%d\n%s\n",ok,ok?"PASS":"FAIL");fclose(f);ReleaseDC(0,dc);ExitWindows(0,0);return 0;
}
