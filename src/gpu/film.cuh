#pragma once

#include "grade.cuh"

namespace polis::gpu {

struct Pixel {
    V3 direct; float depth;
    V3 indirect; float moment;
    V3 albedo; V3 normal;
};
struct Signal { V3 rgb; float variance; };

__global__ void resolve(Pixel* film,Signal* buffer,int count,float scale) {
    int i=int(blockIdx.x*blockDim.x+threadIdx.x);
    if(i>=count) return;
    Pixel p=film[i];
    p.direct*=scale; p.depth*=scale;
    p.indirect*=scale; p.moment*=scale;
    p.albedo=maxv(p.albedo*scale,V3(.054f));
    p.normal=normalize(p.normal);
    film[i]=p;
    float var=fmaxf(p.moment-sq(luma(p.indirect)),0.f);
    buffer[i]={p.indirect/p.albedo,var*scale/sq(luma(p.albedo))};
}

// Edge-stopping a-trous filter. Only demodulated bounce light is filtered.
// Propagate variance between scales and reject across normal, material,
// depth and indirect irradiance boundaries. Direct shadows, highlights,
// reflected images, sky, emission and original albedo stay pixel sharp.
__global__ void filterLight(const Pixel* film,const Signal* src,Signal* dst,int w,int h,
                            int step,float noiseFloor) {
    int x=blockIdx.x*blockDim.x+threadIdx.x,y=blockIdx.y*blockDim.y+threadIdx.y;
    if(x>=w || y>=h) return;
    int i=y*w+x;
    Pixel center=film[i];
    Signal s=src[i];
    if(center.depth==0) { dst[i]=s; return; }
    float total=1, variance=s.variance;
    V3 color=s.rgb;
    float lum=luma(color);
    float spread=(.0013f+float(step)*3.f/h)*center.depth;
    for(int j=-1;j<=1;++j) for(int k=-1;k<=1;++k) {
        if((k==0&&j==0) || x+k*step<0 || x+k*step>=w || y+j*step<0 || y+j*step>=h) continue;
        int index=i+step*(j*w+k);
        Pixel q=film[index]; Signal other=src[index];
        float d=fabsf(q.depth-center.depth)/spread;
        float nd=fmaxf(0,1-dot(q.normal,center.normal));
        float base=sq(.066f*lum+noiseFloor);
        float err=sq(luma(other.rgb)-lum)/(base+7.f*(s.variance+other.variance));
        float edge=d+27*nd+4.f*length2(center.albedo-q.albedo)+err;
        float weight=__expf(-edge)*(j*k==0?.65f:.4225f);
        total+=weight;
        color+=other.rgb*weight;
        variance+=other.variance*sq(weight);
    }
    dst[i]={color/total,variance/(total*total)};
}

__global__ void finish(const Pixel* film,const Signal* light,uint8_t* rgb,int w,int h,
                       int preset,float ev,bool clay) {
    int i=int(blockIdx.x*blockDim.x+threadIdx.x);
    if(i>=w*h) return;
    Pixel pixel=film[i];
    V3 c=pixel.direct+light[i].rgb*pixel.albedo;
    V3 color=tonemap(c,preset,ev,(2*(i%w)+1.f)/w-1,(2*(i/w)+1.f)/h-1,clay);
    float grain=unit(hash32(i*383709u))-.5f;
    rgb[3*i]=encode(color.x,grain);
    rgb[3*i+1]=encode(color.y,grain);
    rgb[3*i+2]=encode(color.z,grain);
}

} // namespace polis::gpu
