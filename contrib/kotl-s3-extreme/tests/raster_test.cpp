#include "kotl_s3_engine.h"
#include <cassert>
#include <vector>
#include <iostream>
using namespace KotlS3;
static uint32_t truth(unsigned r,uint32_t p,uint32_t s,uint32_t d) {
 uint32_t v=0;
 for(unsigned b=0;b<32;b++) {
  unsigned i=unsigned(((p>>b)&1)*4+((s>>b)&1)*2+((d>>b)&1));
  v|=((r>>i)&1u)<<b;
 }
 return v;
}
static void put(std::vector<uint8_t>& v,unsigned pitch,unsigned bytes,unsigned x,unsigned y,uint32_t p) {
 for(unsigned b=0;b<bytes;b++)v[y*pitch+x*bytes+b]=uint8_t(p>>(8*b));
}
int main() {
 for(unsigned bpp:{8u,15u,16u,24u,32u}) {
  unsigned bytes=(bpp+7)/8,w=16,h=12,pitch=w*bytes+8;
  std::vector<uint8_t> v(pitch*h),before,expected;
  Surface s{v.data(),unsigned(v.size()),w,h,pitch,bpp};
  uint32_t pat[64];for(unsigned i=0;i<64;i++)pat[i]=0x12345678u*i+0x112233;
  Raster r;r.pattern=pat;r.left=4;r.top=3;r.right=10;r.bottom=9;r.write_mask=0x5aa5ff0f;r.read_mask=0x7fff35aa;
  for(unsigned op=0;op<256;op++) {
   r.rop=uint8_t(op);
   for(size_t i=0;i<v.size();i++)v[i]=uint8_t(i*37+op);
   before=v;expected=v;
   assert(rectangle(s,r,1,1,12,10));
   for(unsigned y=3;y<9;y++)for(unsigned x=4;x<10;x++) {
    Surface b=s;b.pixels=before.data();uint32_t d=pixel(b,x,y);
    uint32_t val=(d&~r.write_mask)|(truth(op,pat[(y&7)*8+(x&7)],0,d)&r.write_mask);
    put(expected,pitch,bytes,x,y,val);
   }
   assert(v==expected);
   for(auto delta:{std::pair<int,int>{1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,-1}}) {
    v=before;expected=before;
    unsigned sx=3,sy=3,dx=unsigned(3+delta.first),dy=unsigned(3+delta.second),cw=9,ch=7;
    assert(blit(s,r,sx,sy,dx,dy,cw,ch));Surface b=s;b.pixels=before.data();
    for(unsigned yy=0;yy<ch;yy++)for(unsigned xx=0;xx<cw;xx++) {
     unsigned x=dx+xx,y=dy+yy;if(clipped(s,r,int(x),int(y)))continue;
     uint32_t d=pixel(b,x,y),src=pixel(b,sx+xx,sy+yy)&r.read_mask;
     uint32_t val=(d&~r.write_mask)|(truth(op,pat[(y&7)*8+(x&7)],src,d)&r.write_mask);
     put(expected,pitch,bytes,x,y,val);
    }
    assert(v==expected);
   }
  }
  r=Raster{};r.rop=0xcc;r.foreground=0x11223344;r.background=0x55667788;
  uint8_t bits[8]={0xaa,0x80,0xcc,0xcc,0x55,0,0xcc,0xcc};
  for(bool transparent:{false,true}) {
   std::fill(v.begin(),v.end(),0xa5);expected=v;r.mono_transparent=transparent;
   assert(mono(s,r,2,2,9,2,bits,sizeof(bits),4));
   for(unsigned y=0;y<2;y++)for(unsigned x=0;x<9;x++) {
    bool on=(bits[y*4+x/8]&(0x80>>(x&7)))!=0;
    if(on||!transparent)put(expected,pitch,bytes,x+2,y+2,on?r.foreground:r.background);
   }
   assert(v==expected);
  }
  before=v;assert(!mono(s,r,0,0,9,2,bits,4,4));assert(v==before);
  assert(!upload(s,r,0,0,16,12,bits,sizeof(bits),pitch));assert(v==before);
  assert(!rectangle(s,r,INT32_MAX,0,2,2));assert(v==before);
  uint32_t phase=0;assert(!line(s,r,0,0,INT32_MAX,0,0,phase,false));assert(v==before);
 }
 // Fixed coordinate expectations establish endpoint exclusion in all octants.
 std::vector<uint8_t> v(21*21*4);Surface s{v.data(),unsigned(v.size()),21,21,84,32};
 Raster r;r.foreground=0xaabbccdd;r.rop=0xf0;
 for(int dx:{-7,0,7})for(int dy:{-7,0,7}) {
  std::fill(v.begin(),v.end(),0);uint32_t phase=0;
  assert(line(s,r,10,10,10+dx,10+dy,0,phase,false));
  unsigned count=0;for(unsigned y=0;y<21;y++)for(unsigned x=0;x<21;x++)if(pixel(s,x,y))count++;
  assert(count==unsigned(std::max(std::abs(dx),std::abs(dy))));
  assert(pixel(s,unsigned(10+dx),unsigned(10+dy))==0);
 }
 // Styled continuation and clipping must retain the original style phase.
 std::vector<uint8_t> a(60*4),b(60*4);Surface sa{a.data(),240,60,1,240,32},sb=sa;sb.pixels=b.data();
 uint32_t p=0,q=0;assert(line(sa,r,0,0,59,0,1,p,false));
 assert(line(sb,r,0,0,21,0,1,q,false));assert(line(sb,r,21,0,59,0,1,q,false));assert(a==b&&p==q);
 r.left=20;r.right=40;std::fill(b.begin(),b.end(),0);q=0;assert(line(sb,r,0,0,59,0,1,q,false));
 for(unsigned x=0;x<60;x++)assert(pixel(sb,x,0)==((x>=20&&x<40)?pixel(sa,x,0):0));
 std::cout<<"PASS: all 256 ROP3s, 5 pixel depths, masks, 8x8 patterns, six overlap directions, mono transparency, clipped/styled lines, payload rejection\n";
}
