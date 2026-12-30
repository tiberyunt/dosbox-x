#include "drawable_viewport.h"
#include <cassert>
#include <iostream>
int main() {
 auto r=drawable_viewport(960,540,1920,1080,960,540,false);
 assert(r.x==0&&r.y==0&&r.w==1920&&r.h==1080);
 r=drawable_viewport(1512,982,3024,1964,1280,720,true);
 assert(r.x==0&&r.y==0&&r.w==3024&&r.h==1964);
 r=drawable_viewport(1512,982,3024,1964,1512,850,false);
 assert(r.x==0&&r.y==132&&r.w==3024&&r.h==1700);
 r=drawable_viewport(1920,1080,1920,1080,1920,1080,true);
 assert(r.w==1920&&r.h==1080);
 r=drawable_viewport(0,0,0,0,0,0,false);assert(r.w==0&&r.h==0);
 r=fitted_drawable_viewport(1920,1080,960,540,false);assert(r.x==0&&r.y==0&&r.w==1920&&r.h==1080);
 r=fitted_drawable_viewport(2250,1108,960,540,false);assert(r.w==2250&&r.h==1108);
 r=fitted_drawable_viewport(3024,1964,960,540,false);assert(r.w==3024&&r.h==1964);
 r=fitted_drawable_viewport(3024,1964,1920,1080,true);assert(r.w==3024&&r.h==1701&&r.y==131);
 std::cout<<"PASS: Retina 1080p native pixels, fullscreen stretch, aspect-fit and invalid sizes\n";
}
