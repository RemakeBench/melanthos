#pragma once

#include "common.cuh"

namespace polis::gpu {

// Smooth toe and shoulder in linear scene space. Mix the highlights back
// towards a neutral response to retain luminance without neon clipping.
DEV V3 tonemap(V3 color,int preset,float ev,float x,float y,bool clay) {
    float vignette=sq(x*x+y*y)*.053f;
    float meters=preset==8?2.38f:(preset==7?1.31f:(preset==9?1.63f:.99f));
    color*=meters*exp2f(ev)*(1-vignette);
    if(clay) color=V3(luma(color));
    V3 white=color*(color*1.79f+V3(.258f))/(color*(color*1.63f+V3(.90f))+V3(.20f));
    float lum=luma(white);
    V3 mapped=mix(V3(lum),white,1.045f-.11f*smoothStep(.66f,1,lum));
    V3 toe=V3(.003f,.0045f,.007f)*(1-smoothStep(.02f,.29f,lum));
    return clamp(mapped+toe,0,1);
}

DEV uint8_t encode(float x,float dither) {
    float c=x<=.0031308f?12.92f*x:1.055f*__powf(x,1/2.4f)-.055f;
    return uint8_t(clamp(c*255+dither+.5f,0,255));
}

} // namespace polis::gpu
