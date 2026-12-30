#include "kotl_s3_engine.h"
#include <cassert>
#include <vector>
#include <iostream>
#include <limits>
int main() {
 for (uint32_t bpp : {8u,16u,24u,32u}) {
  const uint32_t w=1920,h=1080,bytes=bpp/8,pitch=w*bytes+8;
  std::vector<uint8_t> v(size_t(pitch)*h+32,0xa5), expected;
  KotlS3::Surface s{v.data()+16,uint32_t(v.size()-32),w,h,pitch,bpp};
  assert(KotlS3::fill(s,0,0,w,h,0x12345678));
  for(uint32_t y=0;y<h;y++) {
   for(uint32_t x=0;x<w;x++) for(uint32_t b=0;b<bytes;b++)
    assert(s.pixels[y*pitch+x*bytes+b]==uint8_t(0x12345678>>(8*b)));
   for(uint32_t b=w*bytes;b<pitch;b++) assert(s.pixels[y*pitch+b]==0xa5);
  }
  for(size_t i=16;i<v.size()-16;i++) v[i]=uint8_t(i*37);
  for(auto d : {std::pair<int,int>{1,0},{0,1},{1,1},{-1,-1},{-1,0},{0,-1}}) {
   expected=v;
   const uint32_t sx=4,sy=4,dx=uint32_t(4+d.first),dy=uint32_t(4+d.second),cw=32,ch=16;
   for(uint32_t y=0;y<ch;y++) for(uint32_t x=0;x<cw*bytes;x++)
    expected[16+(dy+y)*pitch+dx*bytes+x]=v[16+(sy+y)*pitch+sx*bytes+x];
   assert(KotlS3::copy(s,sx,sy,dx,dy,cw,ch)); assert(v==expected);
  }
  expected=v;
  assert(!KotlS3::fill(s,0xffffffff,0,1,1,0));
  assert(!KotlS3::fill(s,0,0,0xffffffff,1,0));
  assert(!KotlS3::copy(s,0,0,w-1,h-1,2,2));
  assert(!KotlS3::fill(s,0,0,0,1,0));
  auto bad=s;bad.size--;assert(!KotlS3::fill(bad,0,0,1,1,0));
  bad=s;bad.pitch=1;assert(!KotlS3::fill(bad,0,0,1,1,0));
  bad=s;bad.bpp=15;assert(!KotlS3::fill(bad,0,0,1,1,0));
  assert(v==expected);
  for(int i=0;i<16;i++) assert(v[i]==0xa5 && v[v.size()-1-i]==0xa5);
 }
 std::cout << "PASS: 1080p fills, padded pitches, 8/16/24/32bpp, six overlap directions, bounds and guard bytes\n";
}
