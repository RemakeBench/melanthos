#pragma once

#include "trace.cuh"

namespace polis::gpu {

// Radiance in units of ~1/4 of the unattenuated solar irradiance. The LUT
// is parameterised by view elevation and relative solar azimuth cosine.
constexpr int SKY_W=256, SKY_H=160;
struct Sky {
    V3 sun, direct;
    V3 ambient, haze;
    int preset;
    const V3* table;
    float time;
};

HD Sky skyPreset(int id,const V3* table,float time) {
    if(id==10) return {normalize(V3(.27f,.91f,.315f)),{4.34f,4.13f,3.95f},
                       {.175f,.25f,.368f},{.35f,.55f,.93f},id,table,time};
    if(id==9) return {normalize(V3(.97f,.133f,.21f)),{2.54f,1.24f,.48f},
                      {.195f,.162f,.20f},{.67f,.48f,.40f},id,table,time};
    if(id==8) return {normalize(V3(-.84f,-.061f,-.55f)),V3(),
                      {.054f,.062f,.114f},{.105f,.128f,.242f},id,table,time};
    if(id==7) return {normalize(V3(-.96f,.205f,.16f)),{3.10f,1.64f,.69f},
                      {.18f,.192f,.245f},{.55f,.51f,.56f},id,table,time};
    return {normalize(V3(.73f,.90f,.59f)),{4.18f,3.76f,3.15f},
            {.18f,.247f,.345f},{.38f,.58f,.95f},id,table,time};
}

// Spherical exponential atmosphere. Midpoint integration of the
// single-scattering equation, plus a smooth multiple-scattering closure.
// Use a secant air mass with curvature correction for the sun leg.
DEV V3 scattering(V3 d,V3 sun) {
    constexpr float earth=6371000.f;
    constexpr V3 rayleigh(5.85e-6f,13.55e-6f,33.1e-6f);
    constexpr V3 aerosol(24.e-6f);
    float mu=dot(d,sun);
    float phaseR=.0596831f*(1+mu*mu);
    constexpr float g=.76f;
    float phaseM=(1-g*g)/(4*PI*powf(1+g*g-2*g*mu,1.5f));
    float ymax=70000;
    float rv=earth*d.y;
    float sMax=sqrtf(rv*rv+ymax*(2*earth+ymax))-rv;
    V3 depth,light;
    constexpr int steps=48;
    for(int i=0;i<steps;++i) {
        float t0=sMax*sq(float(i)/steps), t1=sMax*sq(float(i+1)/steps);
        float x=.5f*(t0+t1), dt=t1-t0;
        float h=sqrtf(earth*earth+x*(x+2*rv))-earth;
        float fr=__expf(-h/8000),fm=__expf(-h/1500);
        V3 sigmaR=rayleigh*fr,sigmaM=aerosol*fm;
        V3 delta=(sigmaR+sigmaM)*dt;
        float el=(sun.y*earth+x*mu)/(earth+h);
        V3 incident=sigmaR*(8000*rsqrtf(el*el+.00163f))+sigmaM*(1500*rsqrtf(el*el+.00031f));
        V3 tr=expVec(-depth-delta*.5f-incident);
        light+=tr*(sigmaR*phaseR+sigmaM*(.89f*phaseM))*dt;
        depth+=delta;
    }
    V3 multi=V3(.072f,.11f,.17f)*(V3(1)-expVec(-depth*3));
    return light*V3(4.89f,4.79f,4.86f)+multi;
}

__global__ void prepareSky(Sky sky,V3* table) {
    int x=blockIdx.x*blockDim.x+threadIdx.x, y=blockIdx.y*blockDim.y+threadIdx.y;
    if(x>=SKY_W || y>=SKY_H) return;
    float elev=sq(float(y)/(SKY_H-1)),mu=2.f*x/(SKY_W-1)-1;
    V3 sun(sqrtf(1-sq(sky.sun.y)),sky.sun.y,0);
    float r=sqrtf(1-elev*elev);
    V3 d(mu*r,elev,r*sqrtf(fmaxf(0,1-mu*mu)));
    V3 value;
    if(sky.preset==8) {
        // Residual twilight. Dust reddens the illuminated edge of the
        // atmosphere while the eastern sky falls into Earth's shadow.
        float west=powf(saturate(dot(d,sun)),6);
        float band=__expf(-elev*8);
        value=V3(.035f,.05f,.131f)+V3(.097f,.091f,.112f)*band+
              (V3(.177f,.041f,.021f)+V3(.66f,.255f,.06f)*band)*west*__expf(-elev*5);
    } else {
        value=scattering(d,sun);
        bool low=sky.preset==7 || sky.preset==9;
        value*=low ? V3(1.31f,1.15f,1.16f) : V3(1.74f,2.06f,2.64f);
        value+=low ? V3(.083f,.069f,.086f):V3(.057f,.101f,.218f);
    }
    table[x+y*SKY_W]=value;
}

DEV V3 skyColor(const Sky& sky,V3 d) {
    float a=d.x*d.x+d.z*d.z,b=1-sq(sky.sun.y);
    float mu=clamp((sky.sun.x*d.x+sky.sun.z*d.z)*rsqrtf(fmaxf(1.e-9f,a*b)),-1,1);
    float x=(SKY_W-1)*(.5f+.5f*mu), y=(SKY_H-1)*sqrtf(saturate(d.y));
    int i=min(int(x),SKY_W-2), j=min(int(y),SKY_H-2);
    const V3* p=sky.table+i+j*SKY_W;
    return mix(mix(p[0],p[1],x-i),mix(p[SKY_W],p[SKY_W+1],x-i),y-j);
}

DEV V3 environment(const Sky& sky,Ray ray,bool detailed) {
    V3 d=ray.d;
    V3 rgb=skyColor(sky,d);
    if(d.y<0) {
        // A distant seaward horizon beyond the finite terrain mesh.
        float below=smoothStep(.034f,.15f,-d.y);
        return mix(rgb,sky.ambient*V3(.18f,.33f,.44f),below);
    }
    if(!detailed) return rgb;
    if(sky.preset!=8 && dot(d,sky.sun)>.9999892f)
        return sky.direct*14500;
    if(d.y>.009f) {
        V3 p=(ray.o+d*((2200-ray.o.y)/(d.y+.21f)))*.00111f;
        p.x-=sky.time*.006f; p.y=d.y*7.4f+10.5f;
        float clouds=fractal(p,7);
        float mask=smoothStep(sky.preset==8?.522f:.58f,.75f,clouds);
        mask*=smoothStep(.012f,.105f,d.y);
        V3 light=sky.direct*(.47f-.28f*clouds)+sky.ambient*1.19f;
        if(sky.preset==8) light+=V3(.145f,.053f,.018f)*sq(saturate(dot(sky.sun,d)));
        rgb=mix(rgb,light,.83f*mask);
    }
    return rgb;
}

struct Medium {
    V3 tr{1}, inscatter;
};

DEV Medium air(const Sky& sky,Ray ray,float distance) {
    // Height-integrated marine haze over this finite ray segment.
    float alt=fmaxf(ray.o.y,0.f);
    float rise=distance*ray.d.y*(1/660.f);
    float path=distance*__expf(-alt/660);
    if(fabsf(rise)>.001f) path*=(1-__expf(-rise))/rise;
    V3 tr=expVec(-path*V3(.000148f,.000204f,.000276f));
    float forward=fifth(saturate(dot(ray.d,sky.sun)));
    V3 color=sky.haze+forward*(sky.preset==8 ? V3(.255f,.091f,.052f) : sky.direct*.18f);
    return {tr,(V3(1)-tr)*color};
}

// Integrate a wind-sheared column with turbulent density. Project on the
// column in the plane perpendicular to the view before sampling any noise.
// No fixed-step marching across the whole city or stochastic volume grain.
DEV Medium smoke(const World& world,const Sky& sky,Ray ray,float distance) {
    float tau=0;
    for(int i=0;i<world.plumeCount;++i) {
        const Plume& p=world.plumes[i];
        V3 axis=p.drift+V3(0,p.height,0), origin=p.base-ray.o;
        V3 side=axis-ray.d*dot(axis,ray.d);
        float u=saturate(-dot(origin,side)/fmaxf(1.e-6f,length2(side)));
        V3 centre=origin+axis*u;
        float t=dot(centre,ray.d);
        float radius=p.radius+.075f*u*p.height;
        if(t<0 || t>distance || length2(centre-ray.d*t)>sq(3.5f*radius)) continue;
        V3 q=(ray.d*t-origin)/fmaxf(.22f,radius);
        q.y+=p.phase-1.5f*world.time;
        float swirl=fractal(q*.41f,4);
        V3 delta=(centre-ray.d*t)/radius+V3(.87f,.04f,.32f)*(swirl-.5f);
        tau+=p.density*__expf(-length2(delta))*(1-u)*(1-u)*smoothStep(.18f,.65f,swirl)*2.8f;
    }
    float t=__expf(-tau);
    return {V3(t),(sky.direct*.12f+sky.ambient*1.27f)*(1-t)};
}

} // namespace polis::gpu
