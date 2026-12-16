#pragma once

#include "lighting.cuh"

namespace polis::gpu {

struct Waves {
    V3 normal;
    float alpha,foam;
};

DEV Waves waves(const World& world,const Surface& h,float footprint,float time) {
    bool sea=h.mat==SEA;
    float exposure=sea?.71f+.29f*smoothStep(192,314,h.p.z):.29f;
    V3 p=h.p;
    // Deep-water dispersion relation omega^2 = gk. Wind gusts and crossed
    // trains of swell split the wavefronts; short ripples ride on them.
    V3 slope;
    float variance=0;
    V3 wind=V3(-.74f,0,-.56f)*time;
    float swell=noise((p+wind)*.071f);
    float strength=.61f+.88f*swell;
    V3 warp=V3(swell,0,noise((p+wind)*.095f+V3(2.3f)))-V3(.5f,0,.5f);
    warp+=V3(noise((p+wind)*.54f),0,noise((p+wind)*.38f+V3(8.45f)))*.42f;
    V3 crest=V3();
    for(int i=0;i<36;++i) {
        float a=.83f+1.45f*(unit(hash32(i+12))*2-1);
        float k=.51f*exp2f(float(i)*.231f);
        float amplitude=exposure*(.044f-.00068f*i);
        V3 dir(cosf(a),0,sinf(a));
        float resolved=smoothStep(7.f,1.1f,k*footprint);
        float theta=k*dot(dir,p+warp*fminf(3.4f,4.f/sqrtf(k)))-time*sqrtf(9.81f*k)+i*4.67f;
        float s,c; __sincosf(theta,&s,&c);
        slope+=dir*(amplitude*resolved*c);
        crest+=dir*(amplitude*resolved*s);
        variance+=sq(amplitude)*(.5f*(1-sq(resolved)));
    }
    slope*=strength*clamp(1+dot(crest,V3(.72f,0,.68f)),.67f,1.46f);
    float foam=0;
    for(int i=0;sea && i<world.wakeCount;++i) {
        Wake w=world.wakes[i];
        V3 forward=normalize(w.velocity);
        V3 d=h.p-w.stern-time*w.velocity;
        float t=-dot(d,forward),u=t/fmaxf(1,w.length);
        if(t<0 || u>1) continue;
        V3 side(-forward.z,0,forward.x);
        float offset=dot(d,side);
        float radius=w.width*.5f+.26f*t;
        float edge=fabsf(offset)-radius;
        if(edge>4) continue;
        float arms=__expf(-sq(edge/(.42f+.15f*w.width)));
        float centre=__expf(-sq(offset/fmaxf(.1f,radius)));
        float bubbles=fractal(p*2.8f-V3(0,time*.7f,0),4);
        foam=fmaxf(foam,saturate((1-u)*(arms+centre*.71f)*(bubbles*2-.45f)));
        slope+=side*(signNZ(offset)*.25f*arms*cosf(edge*5)*(1-u));
    }
    return {perturb(h.normal,slope,h.ng),sqrtf(.00047f+variance*.46f),foam};
}

DEV float waterFresnel(float c) {
    c=saturate(c);
    float ct=sqrtf(1-(1-c*c)*.5625f);
    float rs=(c-1.333f*ct)/(c+1.333f*ct);
    float rp=(ct-1.333f*c)/(ct+1.333f*c);
    return .5f*(rs*rs+rp*rp);
}

// Trace the submerged bed through the wavy interface. Direct transmission
// along both paths is spectrally attenuated. At depth only the integrated
// blue-green water-column scattering remains.
__device__ __noinline__ V3 underwater(const World& world,const Sky& sky,const Surface& h,
                                      V3 d,float dt,float footprint) {
    constexpr V3 extinction(.413f,.144f,.099f);
    V3 tr=transmitWater(d,h.normal);
    Ray ray={h.offset(tr),tr};
    Hit hit=trace(world,ray,dt,47.f);
    V3 ambient=sky.ambient*V3(.033f,.101f,.236f)+sky.direct*V3(.00028f,.0019f,.0043f);
    if(hit.instance==NONE) return ambient;
    Surface s=surface(world,ray,hit);
    Material m=evaluate(s,footprint,false,false);
    float dep=fmaxf(.01f,h.p.y-s.p.y);
    V3 tint=expVec(-extinction*hit.t);
    V3 volume=ambient*(V3(1)-expVec(-extinction*(2*hit.t)));
    V3 irradiance=sky.ambient*expVec(-extinction*(1.3f*dep));
    V3 sun=-transmitWater(-sky.sun,V3(0,1,0));
    float nl=saturate(dot(sun,s.normal));
    if(sky.preset!=8 && nl>0 && visible(world,s,sun,dt,INF,OPAQUE_ONLY)) {
        float light=1;
        if(dep<8) {
            V3 q=(s.p+sun*dep)*2+V3(dt+world.time)*.62f;
            float lens=fabsf(noise(q)+.45f*noise(q*2.2f)-.71f);
            light+=(.69f*__expf(-sq(lens/.047f))-.113f)*(.8f-dep*.1f);
        }
        irradiance+=expVec(-extinction*(dep/sun.y))*sky.direct*((.88f/PI)*nl*light);
    }
    return volume+(m.color*tint*irradiance);
}

DEV V3 ocean(const World& world,const Sky& sky,Surface& h,V3 v,Sampler& rng,float dt,
             float footprint,V3& reflection,float& coefficient) {
    Waves w=waves(world,h,footprint,world.time+dt);
    h.normal=w.normal;
    if(dot(h.normal,v)<.002f) h.normal=h.ng;
    V3 mirror=reflectRay(-v,h.normal);
    if(dot(mirror,h.ng)<.001f) {
        mirror=normalize(mirror+h.ng*(.001f-dot(mirror,h.ng)));
        h.normal=normalize(mirror+v);
    }
    reflection=mirror;
    coefficient=(1-w.foam)*waterFresnel(dot(h.normal,v));
    V3 rgb=underwater(world,sky,h,-v,dt,footprint)*(1-w.foam-coefficient);
    if(sky.preset==8) {
        rgb+=lampLight(world,h,v,{},rng,dt,true);
    } else {
        V3 l=sunSample(sky,rng);
        V3 glint=glossy(h.normal,v,l,w.alpha,V3(.0204f));
        if((maxcomp(glint)>.0004f || w.foam>0) && visible(world,h,l,dt)) {
            rgb+=sky.direct*(limit(glint,.96f)+V3(w.foam*.24f*l.y));
        }
    }
    return rgb+sky.ambient*(.8f*w.foam);
}

} // namespace polis::gpu
