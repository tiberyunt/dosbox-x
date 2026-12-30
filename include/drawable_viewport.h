/* Drawable-pixel viewport calculation. GPL-2.0-or-later. */
#ifndef DRAWABLE_VIEWPORT_H
#define DRAWABLE_VIEWPORT_H
#include <cstdint>
struct DrawableViewport { int x,y,w,h; };
inline DrawableViewport drawable_viewport(int logical_w,int logical_h,int drawable_w,int drawable_h,
                                         int clip_w,int clip_h,bool stretch_fullscreen)
{
    if (logical_w<=0 || logical_h<=0 || drawable_w<=0 || drawable_h<=0)
        return {0,0,0,0};
    if (stretch_fullscreen) return {0,0,drawable_w,drawable_h};
    const int w=int(int64_t(clip_w)*drawable_w/logical_w);
    const int h=int(int64_t(clip_h)*drawable_h/logical_h);
    return {(drawable_w-w)/2,(drawable_h-h)/2,w,h};
}
inline DrawableViewport fitted_drawable_viewport(int dw,int dh,int source_w,int source_h,bool aspect)
{
    if(dw<=0 || dh<=0 || source_w<=0 || source_h<=0) return {0,0,0,0};
    if(!aspect) return {0,0,dw,dh};
    int w=dw,h=dh;
    if(int64_t(dw)*source_h<=int64_t(dh)*source_w) h=int(int64_t(dw)*source_h/source_w);
    else w=int(int64_t(dh)*source_w/source_h);
    return {(dw-w)/2,(dh-h)/2,w,h};
}
#endif
