#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned long U32;
static void out32(unsigned short port,U32 v);
#pragma aux out32 = "mov ax,cx" "shl eax,16" "mov ax,bx" "out dx,eax" parm [dx] [cx bx] modify [ax];
static U32 in32(unsigned short port);
#pragma aux in32 = "in eax,dx" "mov edx,eax" "shr edx,16" parm [dx] value [dx ax];
static U32 rd(unsigned short i) {out32(0x2e0,i);return in32(0x2e4);}
int PASCAL WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cmd,int show) {
 HDC dc=GetDC(0),mem;HBRUSH b,old;HBITMAP bm,ob;RECT r;U32 f0,c0;COLORREF color=RGB(0x12,0x34,0x56),px;int fail=0,i;
 FILE *f=fopen("C:\\KOTLTEST.TXT","w");
 (void)hi;(void)hp;(void)cmd;(void)show;
 fprintf(f,"Kotl S3 Extreme Windows 3.11 GDI test\n%dx%d bits=%d planes=%d\n",GetDeviceCaps(dc,HORZRES),GetDeviceCaps(dc,VERTRES),GetDeviceCaps(dc,BITSPIXEL),GetDeviceCaps(dc,PLANES));
 fprintf(f,"ID=%08lx engine=%lux%lux%lu pitch=%lu base=%lu\n",rd(0),rd(4),rd(5),rd(7),rd(6),rd(19));
 if(GetDeviceCaps(dc,HORZRES)!=1920||GetDeviceCaps(dc,VERTRES)!=1080||GetDeviceCaps(dc,BITSPIXEL)<24)fail++;
 f0=rd(16);c0=rd(17);
 b=CreateSolidBrush(color);SetRect(&r,100,100,220,220);FillRect(dc,&r,b);DeleteObject(b);
 px=GetPixel(dc,110,110);fprintf(f,"solid fill=%08lx expected=%08lx\n",px,color);if(px!=color)fail++;
 BitBlt(dc,300,100,120,120,dc,100,100,SRCCOPY);
 px=GetPixel(dc,310,110);fprintf(f,"screen copy=%08lx\n",px);if(px!=color)fail++;
 /* Overlap down/right must not smear the contrasting stripe. */
 b=CreateSolidBrush(RGB(255,0,0));SetRect(&r,100,100,120,220);FillRect(dc,&r,b);DeleteObject(b);
 BitBlt(dc,110,110,110,110,dc,100,100,SRCCOPY);
 px=GetPixel(dc,115,115);fprintf(f,"overlap stripe=%08lx\n",px);if(px!=RGB(255,0,0))fail++;
 px=GetPixel(dc,135,115);if(px!=color)fail++;
 /* Software fallback: memory bitmap upload, XOR and text. */
 mem=CreateCompatibleDC(dc);bm=CreateCompatibleBitmap(dc,64,64);ob=SelectObject(mem,bm);
 b=CreateSolidBrush(RGB(0,255,0));old=SelectObject(mem,b);PatBlt(mem,0,0,64,64,PATCOPY);SelectObject(mem,old);DeleteObject(b);
 BitBlt(dc,500,100,64,64,mem,0,0,SRCCOPY);if(GetPixel(dc,510,110)!=RGB(0,255,0))fail++;
 PatBlt(dc,500,100,64,64,DSTINVERT);if(GetPixel(dc,510,110)!=RGB(255,0,255))fail++;
 SelectObject(mem,ob);DeleteObject(bm);DeleteDC(mem);
 TextOut(dc,100,250,"Kotl S3 Extreme - 1920x1080 True Color",40);
 /* Probe a range of RGB values through accelerated fills. */
 for(i=0;i<32;i++) {
  COLORREF q=RGB(i*7,i*3,i*5);b=CreateSolidBrush(q);SetRect(&r,700+i*8,100,708+i*8,180);FillRect(dc,&r,b);DeleteObject(b);
  if(GetPixel(dc,702+i*8,120)!=q)fail++;
 }
 fprintf(f,"accelerated fills delta=%lu screen copies delta=%lu\n",rd(16)-f0,rd(17)-c0);
 if(rd(16)<=f0||rd(17)<=c0)fail++;
 fprintf(f,"failures=%d\n%s\n",fail,fail?"FAIL":"PASS");fclose(f);ReleaseDC(0,dc);
 ExitWindows(0,0);return 0;
}
