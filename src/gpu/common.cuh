#pragma once

#include "../core.hpp"
#include <cuda_runtime.h>

#define DEV __device__ __forceinline__
namespace polis::gpu {

struct Ray { V3 o, d; };

struct World {
    const Tri* tris;
    const Smooth* smooth;
    const Node *blas,*tlas;
    const Instance* instances;
    const Lamp* lamps;
    const Plume* plumes;
    const Wake* wakes;
    int lampCount,plumeCount,wakeCount;
    float time,shutter;
    int lightMode; // 0 clay (show the flame shapes), 1 daylight, 2 lamps alight
    uint32_t seaInstance,seaTriangle; // analytic interface over the SEA proxy, NONE for dry scenes
    const float* shelf; // smoothed shoaling potential, static terrain and breakwaters
};

constexpr float INF=1.e20f;
DEV float sq(float x) { return x*x; }
DEV float fifth(float x) { float b=x*x; return b*b*x; }
DEV float phase(float x) { return x-floorf(x); }
DEV float luma(V3 a) { return dot(a,V3(.2126f,.7152f,.0722f)); }
DEV V3 expVec(V3 v) { return {__expf(v.x),__expf(v.y),__expf(v.z)}; }
DEV float smoothStep(float a,float b,float v) {
    float t=saturate((v-a)/(b-a)); return t*t*(3-2*t);
}
DEV V3 limit(V3 c,float cap) {
    return c*(cap/fmaxf(maxcomp(c),cap));
}

// Avalanche hash. Frame time intentionally stays out of all sample dimensions.
DEV uint32_t hash32(uint32_t x) {
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^(x>>16);
}
DEV float unit(uint32_t x) { return (x>>8)*0x1p-24f; }

struct Sampler {
    uint32_t key, n, dim=0;
    DEV float next() {
        return unit(hash32(key+0xabf14391u*(++dim)+0xab7bf6c3u*n));
    }
    // Per-pixel low-discrepancy pairs. Scramble each sample index with an
    // odd multiplier before reflecting its digits. The first 2^n samples
    // still cover all n-bit prefixes for both dimensions.
    DEV float2 pair(uint32_t axis) const {
        uint32_t base=hash32(key+0x9e3779b9u*(axis+1));
        uint32_t i=(n*(base|1u)+hash32(base+3))&65535, a=__brev(i), b=a;
        b^=(b&0x00ff00ffu)<<8; b^=(b&0x0f0f0f0fu)<<4;
        b^=(b&0x33333333u)<<2; b^=(b&0x55555555u)<<1;
        return make_float2(unit(a+base),unit(b+hash32(base+1)));
    }
};

DEV V3 basisX(V3 n) {
    return normalize(fabsf(n.y)<.985f ? V3(n.z,0,-n.x) : V3(0,-n.z,n.y));
}
DEV V3 localToWorld(V3 n,V3 local) {
    V3 x=basisX(n);
    return x*local.x+cross(n,x)*local.y+n*local.z;
}
DEV V3 disk(float2 u) {
    float c,s; __sincosf(u.y*TAU,&s,&c);
    return V3(c,s,0)*sqrtf(u.x);
}
DEV V3 cosine(V3 n,float2 u) {
    V3 p=disk(u);
    p.z=sqrtf(1-u.x);
    return localToWorld(n,p);
}
DEV V3 reflectRay(V3 d,V3 n) { return d-n*(2*dot(d,n)); }
DEV V3 transmitWater(V3 d,V3 n) {
    constexpr float ior=1.f/1.333f;
    float ci=-dot(d,n);
    return d*ior+n*(ior*ci-sqrtf(1-ior*ior*(1-ci*ci)));
}

// Continuous solid noise and its analytic spatial gradient. No texture fetches.
struct Noise { float value; V3 grad; };
DEV Noise noiseGrad(V3 p) {
    int i=__float2int_rd(p.x), j=__float2int_rd(p.y), k=__float2int_rd(p.z);
    V3 f=p-V3(float(i),float(j),float(k));
    V3 s=f*f*(V3(3)-2*f), ds=f*(V3(1)-f)*6;
    constexpr uint32_t X=0x2d39f523u,Y=0xb524ee5bu,Z=0x63074af9u;
    uint32_t n=i*X+j*Y+k*Z;
    float a=unit(hash32(n)),b=unit(hash32(n+X));
    float c=unit(hash32(n+Y)),d=unit(hash32(n+X+Y));
    float e=unit(hash32(n+Z)),f1=unit(hash32(n+X+Z));
    float g=unit(hash32(n+Y+Z)),h=unit(hash32(n+X+Y+Z));
    float u=mix(a,b,s.x),v=mix(c,d,s.x),w=mix(e,f1,s.x),q=mix(g,h,s.x);
    float l=mix(u,v,s.y),r=mix(w,q,s.y);
    float dx=mix(mix(b-a,d-c,s.y),mix(f1-e,h-g,s.y),s.z);
    return {mix(l,r,s.z),ds*V3(dx,mix(v-u,q-w,s.z),r-l)};
}
DEV float noise(V3 p) { return noiseGrad(p).value; }
DEV float fractal(V3 p,int levels) {
    float v=0, w=.5f;
    for(int i=0;i<levels;++i) {
        v+=w*(noise(p)-.5f);
        p=(p-V3((p.x+p.y+p.z)*(2.f/3)))*2.07f+V3(7.47f,-1.17f,3.43f);
        w*=.53f;
    }
    return v+.5f;
}
} // namespace polis::gpu
