#include <dos.h>
#include <stdio.h>
#include <string.h>
#include <conio.h>
typedef unsigned long U32;
static void out32(unsigned short port,U32 v);
#pragma aux out32 = "mov ax,cx" "shl eax,16" "mov ax,bx" "out dx,eax" parm [dx] [cx bx] modify [ax];
static U32 in32(unsigned short port);
#pragma aux in32 = "in eax,dx" "mov edx,eax" "shr edx,16" parm [dx] value [dx ax];
static U32 rd(unsigned short i) {out32(0x2e0,i);return in32(0x2e4);}
static void wr(unsigned short i,U32 v) {out32(0x2e0,i);out32(0x2e4,v);}
static unsigned char info[512];
static unsigned short getw(int o){return *(unsigned short *)(info+o);}
static U32 pixel(U32 pos,unsigned bytes) {
 union REGS r; unsigned i; U32 v=0;
 for(i=0;i<bytes;i++,pos++) {
  memset(&r,0,sizeof(r));r.w.ax=0x4f05;r.w.dx=(unsigned short)(pos>>16);int86(0x10,&r,&r);
  v|=(U32)*(unsigned char __far *)MK_FP(0xa000,(unsigned short)pos)<<(i*8);
 }
 return v;
}
int main(void) {
 FILE *f=fopen("C:\\VBETEST.TXT","w"); union REGS r;struct SREGS s;unsigned modes[4]={0x246,0x304,0x374,0x375};unsigned n;int fail=0;
 fprintf(f,"Kotl S3 Extreme VBE/2D integration test\nID=%08lx ABI=%08lx VRAM=%lu\n",rd(0),rd(1),rd(3));
 if(rd(0)!=0x4c544f4bUL) fail++;
 for(n=0;n<4;n++) {
  unsigned mode=modes[n],bpp=(n&1)?24:32,pitch,bytes=bpp/8,width=n<2?1920:2560,height=n<2?1080:1600; U32 color=n?0x123456UL:0x00123456UL,actual;
  memset(&r,0,sizeof(r));segread(&s);s.es=FP_SEG(info);r.w.di=FP_OFF(info);r.w.ax=0x4f01;r.w.cx=mode;int86x(0x10,&r,&r,&s);
  pitch=getw(16);
  fprintf(f,"mode %03x: ax=%04x attr=%04x %ux%ux%u pitch=%u\n",mode,r.w.ax,getw(0),getw(18),getw(20),info[25],pitch);
  if(r.w.ax!=0x004f || getw(18)!=width ||getw(20)!=height||info[25]!=bpp){fail++;continue;}
  memset(&r,0,sizeof(r));r.w.ax=0x4f02;r.w.bx=mode | (n>=2?0x4000:0);int86(0x10,&r,&r);
  fprintf(f,"set ax=%04x engine=%lux%lux%lu pitch=%lu base=%lu\n",r.w.ax,rd(4),rd(5),rd(7),rd(6),rd(19));
  if(r.w.ax!=0x004f||rd(6)!=pitch||rd(7)!=bpp){fail++;continue;}
  if(n>=2) {
   wr(10,width-1);wr(11,height-1);wr(12,1);wr(13,1);wr(14,color);wr(15,1);if(rd(18))fail++;
   wr(8,width-1);wr(9,height-1);wr(10,10);wr(11,10);wr(15,2);if(rd(18))fail++;
   fprintf(f,"LFB-only mode: fill/copy commands accepted; no banked pixel readback\n");continue;
  }
  wr(10,width-1);wr(11,height-1);wr(12,1);wr(13,1);wr(14,color);wr(15,1);
  actual=pixel((U32)(height-1)*pitch+(U32)(width-1)*bytes,bytes);
  fprintf(f,"bottom-right fill error=%lu pixel=%08lx\n",rd(18),actual);if(rd(18)||actual!=color)fail++;
  wr(8,width-1);wr(9,height-1);wr(10,10);wr(11,10);wr(15,2);
  actual=pixel(10UL*pitch+10UL*bytes,bytes);fprintf(f,"copy error=%lu pixel=%08lx\n",rd(18),actual);if(rd(18)||actual!=color)fail++;
  wr(10,0xffffffffUL);wr(15,1);if(rd(18)!=1)fail++;
  /* Nonzero display start: engine coordinates must follow the visible page. */
  memset(&r,0,sizeof(r));r.w.ax=0x4f07;r.w.dx=40;int86(0x10,&r,&r);
  wr(10,20);wr(11,20);wr(14,color);wr(15,1);
  actual=pixel(60UL*pitch+20UL*bytes,bytes);
  fprintf(f,"offset=%lu expected=%lu fill=%08lx\n",rd(19),40UL*pitch,actual);if(rd(19)!=40UL*pitch||actual!=color||rd(18))fail++;
 }
 memset(&r,0,sizeof(r));r.w.ax=3;int86(0x10,&r,&r);
 fprintf(f,"fills=%lu copies=%lu failures=%d\n%s\n",rd(16),rd(17),fail,fail?"FAIL":"PASS");fclose(f);return fail?1:0;
}
