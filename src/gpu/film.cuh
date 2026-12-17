#pragma once

#include "grade.cuh"

namespace polis::gpu {

struct Pixel {
    V3 direct; float depth;
    V3 indirect; float moment;
    V3 albedo; V3 normal;
};
struct Signal { V3 rgb; float variance; };

// With a thin lens the radius (pixels) is aperture * focalPixels *
// |1/z - 1/focus|, where z is distance along the optical axis. Measure it
// per pupil sample. Averaging depth first would make a sharp strand in
// front of a distant wall look like a single out-of-focus surface.
constexpr float SHARP_RADIUS=1.5f;
struct LensStats {
    float energy, spread;
};
DEV LensStats lensSample(V3 direct,float axialDepth,float focus,float aperturePixels) {
    float radius=aperturePixels*fabsf(1.f/fmaxf(.001f,axialDepth)-1.f/focus);
    return {luma(direct*direct),saturate((radius-SHARP_RADIUS)/8.f)};
}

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

// Edge-stopping a-trous filter. Only demodulated bounce light enters here.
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

// Estimate the error of the mean direct RGB in the same weighted norm
// as the sample energy. Add the bounce variance before spatial filtering
// since foreground and background can exchange their share of the pupil.
// Correlation and stratified sampling make this a guide to uncertainty.
__global__ void lensResolve(const Pixel* film,const Signal* light,const LensStats* stats,
                            Signal* src,int count,int spp) {
    int i=int(blockIdx.x*blockDim.x+threadIdx.x);
    if(i>=count) return;
    Pixel p=film[i];
    float direct=fmaxf(0.f,stats[i].energy/spp-luma(p.direct*p.direct));
    float bounce=fmaxf(0.f,p.moment-sq(luma(p.indirect)));
    src[i]={p.direct+light[i].rgb*p.albedo,(direct+bounce)/(spp-1)};
}

// Reconstruct only where the physical blur disc is already
// larger than the pixel. Depth and normals can differ arbitrarily within
// that disc. Stop instead at changes of pupil coverage and at colour
// differences too large to be explained by the sampling noise.
__global__ void filterLens(const Signal* src,const LensStats* stats,Signal* dst,int w,int h,float scale) {
    int x=blockIdx.x*blockDim.x+threadIdx.x,y=blockIdx.y*blockDim.y+threadIdx.y;
    if(x>=w || y>=h) return;
    int i=y*w+x;
    float spread=stats[i].spread*scale;
    V3 c=src[i].rgb;
    if(spread==0.f) { dst[i]=src[i]; return; }
    float sigma=.55f+1.45f*spread;
    float falloff=.5f/sq(sigma);
    float total=1.f;
    V3 sum=c;
    for(int j=-4;j<=4;++j) for(int k=-4;k<=4;++k) {
        if((!j && !k) || x+k<0 || x+k>=w || y+j<0 || y+j>=h) continue;
        int q=i+j*w+k;
        float other=stats[q].spread*scale;
        if(other==0.f) continue;
        V3 d=src[q].rgb-c;
        float error=luma(d*d)/(src[i].variance+src[q].variance+1.e-12f);
        float edge=16.f*sq(spread-other)+.5f*fmaxf(0.f,error-4.f);
        float weight=__expf(-float(j*j+k*k)*falloff-edge);
        sum+=src[q].rgb*weight;
        total+=weight;
    }
    dst[i]={mix(c,sum/total,smoothStep(0,.65f,spread)),0};
}

__global__ void finish(const Pixel* film,const Signal* light,bool combined,uint8_t* rgb,int w,int h,
                       int preset,float ev,bool clay) {
    int i=int(blockIdx.x*blockDim.x+threadIdx.x);
    if(i>=w*h) return;
    Pixel pixel=film[i];
    V3 c=combined?light[i].rgb:pixel.direct+light[i].rgb*pixel.albedo;
    V3 color=tonemap(c,preset,ev,(2*(i%w)+1.f)/w-1,(2*(i/w)+1.f)/h-1,clay);
    float grain=unit(hash32(i*383709u))-.5f;
    rgb[3*i]=encode(color.x,grain);
    rgb[3*i+1]=encode(color.y,grain);
    rgb[3*i+2]=encode(color.z,grain);
}

} // namespace polis::gpu
