#pragma once

#include "lighting.cuh"

namespace polis::gpu {

struct Waves {
    V3 normal;
    float alpha,foam,spread;
};

// Surface froth gathers in patches, with thin strands around the larger
// clear pockets. Use the same breakup on receding surf and turbulent wakes.
DEV float froth(V3 p,float time,float pixel) {
    V3 q=p+V3(.104f,.23f,.163f)*time;
    float streak=fractal(q*1.71f,3);
    float fizz=field(q+V3(streak*.094f),15.f,pixel).value;
    float cell=smoothStep(.052f,.008f,fabsf(streak+.28f*fizz-.55f));
    float lace=smoothStep(.61f,.76f,streak+.33f*fizz);
    return saturate(.81f*cell+lace)*smoothStep(.14f,.47f,fizz+.09f);
}

DEV void sternWash(const World& world,V3 p,float time,float pixel,V3& slope,float& foam) {
    for(int i=0;i<world.wakeCount;++i) {
        Wake w=world.wakes[i];
        if(w.length<=0 || w.width<=0 || length2(w.velocity)<.001f) continue;
        V3 forward=normalize(w.velocity);
        V3 d=p-w.stern-time*w.velocity;
        float t=-dot(d,forward),u=t/fmaxf(1,w.length);
        if(t<-1 || u>1) continue;
        V3 side(-forward.z,0,forward.x);
        float offset=dot(d,side);
        float radius=w.width*.44f+.345f*fmaxf(t,0);
        if(fabsf(offset)>radius+4) continue;
        V3 drift=p-forward*(.31f*time);
        float eddy=fractal(drift*.77f+V3(0,time*.33f,0),3)-.5f;
        float rolloff=field(drift,.387f,pixel).value;
        float edge=fabsf(offset)-radius+eddy*(1.31f+1.6f*u)+.37f*sinf(t*1.78f+offset);
        float fade=smoothStep(-1,.48f,t)*smoothStep(1,.05f,u);
        float width=.157f+.038f*w.width+.018f*t;
        float arms=__expf(-sq(edge/width))+.36f*__expf(-sq((edge+.74f+.02f*t)/width));
        float centre=__expf(-sq((offset+3.5f*eddy)/fmaxf(.16f,.19f*w.width+.077f*t)));
        float bubbles=froth(drift,time,pixel);
        float wash=arms*(.14f+rolloff)+centre*(.72f+eddy-rolloff*.55f)*(1-u);
        foam=fmaxf(foam,saturate(fade*wash*(1.19f*bubbles-.27f)));
        // Outgoing diverging waves, then shorter transverse crests behind
        // the stern. Their spacing increases with vessel speed.
        float k=9.81f/fmaxf(.8f,length2(w.velocity));
        float roll=__expf(-sq((edge+.63f)/1.41f))*cosf(k*(edge+.29f));
        slope+=(side+.345f*forward*signNZ(offset))*(signNZ(offset)*.235f*fade*roll);
        slope+=forward*(.14f*centre*fade*cosf(k*(t+eddy)));
    }
}

// Probe the actual shelf beneath the interface. The shoaling wave and
// opposing return train follow ledges, rubble and the exposed island rims.
DEV void swash(const World& world,const Surface& h,float dt,float pixel,float crest,
               float exposure,V3& slope,float& foam) {
    Ray probe{h.offset(-h.ng),-h.ng};
    Hit bed=trace(world,probe,dt,1.45f);
    if(bed.instance==NONE) return;
    Surface s=surface(world,probe,bed);
    if(s.mat!=WET_ROCK && s.mat!=CRAG && s.mat!=SCRUB && s.mat!=SAND &&
       s.mat!=LIMESTONE && s.mat!=SOIL) return;
    float time=world.time+dt;
    V3 p=h.p;
    V3 turbulent=p+V3(.17f,.31f,.22f)*time;
    Noise a=field(turbulent,1.87f,pixel),b=field(turbulent,5.71f,pixel);
    float shallows=smoothStep(1.44f,.09f,bed.t)*exposure;
    float surge=.5f+.5f*cosf(4.9f*bed.t+2.7f*time+2.38f*a.value+3.1f*crest);
    V3 out=s.normal-h.ng*dot(h.ng,s.normal);
    float rebound=sinf(13.f*bed.t-5.74f*time+2.47f*a.value);
    slope+=(out*(.155f*rebound)+a.grad*.135f+b.grad*.102f)*shallows;
    float rim=bed.t+.52f*(a.value-.5f)+.33f*(b.value-.5f);
    float wash=smoothStep(.27f+.57f*surge,-.028f,rim);
    float edge=__expf(-sq((rim-.26f-.32f*surge)/.076f));
    float lather=froth(p,time,pixel)*smoothStep(.14f,.61f,field(turbulent,.61f,pixel).value);
    foam=fmaxf(foam,saturate((wash*(.36f+.93f*surge)+.62f*edge)*lather*shallows));
}

DEV Waves waves(const World& world,const Surface& h,V3 v,float pixel,float dt) {
    float time=world.time+dt;
    bool sea=h.mat==SEA;
    V3 p=h.p;
    // The two moles interrupt long-period swell. Small capillary waves
    // continue to form on the protected side of the arms.
    float shelter=smoothStep(168,125,fabsf(p.x))*smoothStep(294,229,p.z);
    float exposure=sea?1-.50f*shelter:.21f;
    V3 wind(-.47f,0,-.88f);
    V3 q=p-wind*time;
    Noise gust=field(q,.047f,pixel);
    V3 drift=V3(gust.value-.5f,0,field(q,.075f,pixel).value-.5f);
    float offshore=field(q*V3(1,1,2.1f),.009f,pixel).value-.5f;
    float strength=clamp(1+.71f*drift.x+.53f*drift.z+.52f*offshore,.52f,1.54f);
    V3 swirl=V3(field(q,.42f,pixel).value-.5f,0,field(q,.57f,pixel).value-.5f);
    V3 slope;
    float crest=0,variance=0;
    // Stratified logarithmic wavelengths, with a broad crossed train
    // and a narrower fetch from the mouth. Deep-water dispersion, with
    // surface tension at the short end. Integrate the unresolved power
    // into the glossy lobe across the projected footprint of this ray.
    float grazing=rsqrtf(.028f+sq(dot(h.ng,v)));
    #pragma unroll 1
    for(int i=0;i<64;++i) {
        float a=-2.04f+(i%3?1.19f:2.87f)*(2*unit(hash32(i+173))-1);
        float k=.215f*exp2f(.158f*(i+unit(hash32(i+343))));
        float peak=smoothStep(.3f,2.1f,k)*smoothStep(84,13,k);
        float amp=(.018f+.024f*peak)*mix(exposure*exposure,sqrtf(exposure),smoothStep(.3f,6.f,k));
        V3 dir;
        __sincosf(a,&dir.z,&dir.x);
        float delta=k*pixel*sqrtf(1+sq(dot(dir,v)*grazing));
        float resolved=smoothStep(5.28f,1.73f,delta);
        float w=sqrtf(k*(9.81f+.000073f*k*k));
        V3 domain=p+(drift*3.84f+swirl*.68f)*rsqrtf(.67f+k);
        float theta=k*dot(dir,domain)-time*w+TAU*unit(hash32(i+819));
        float s,c; __sincosf(theta,&s,&c);
        slope+=dir*(amp*resolved*c);
        crest+=amp*resolved*s*smoothStep(34,12,k);
        variance+=sq(amp)*(.5f*(1-sq(resolved)));
    }
    // Shorten the windward face of each packet. The occasional steep
    // capillary facet riding over its lip can return a flash of sun.
    float breaking=smoothStep(.19f,.52f,crest*strength);
    slope*=strength*clamp(1+crest*1.63f+1.12f*breaking,.65f,2.76f);
    float foam=0;
    if(sea) {
        float cap=smoothStep(.39f,.62f,crest*strength);
        if(cap>0) foam=cap*froth(p,time,pixel)*.68f;
        swash(world,h,dt,pixel,crest,exposure,slope,foam);
        sternWash(world,p,time,pixel,slope,foam);
    }
    float spread=.026f+.124f*exposure*strength;
    return {perturb(h.normal,slope,h.ng),sqrtf(.00026f+variance*.39f),foam,spread};
}

DEV float waterFresnel(float c) {
    c=saturate(c);
    float ct=sqrtf(1-(1-c*c)*.5625f);
    float rs=(c-1.333f*ct)/(c+1.333f*ct);
    float rp=(ct-1.333f*c)/(ct+1.333f*c);
    return .5f*(rs*rs+rp*rp);
}

// Thin-lens approximation to caustic folds from crossed wave packets.
// The footprint Jacobian of the transmitted bundle approaches zero where
// neighbouring rays converge. Finite source size and the pixel broaden it.
DEV float focusing(V3 crossing,float depth,float pixel,float time) {
    float strength=smoothStep(8,3,depth)*smoothStep(.127f,.029f,pixel);
    if(strength==0) return 1;
    V3 q=crossing+V3(.29f,0,.47f)*time;
    V3 pos=crossing+V3(field(q,1.47f,pixel).value,0,field(q,1.08f,pixel).value)*.36f;
    float xx=0,xz=0,zz=0;
    #pragma unroll
    for(int i=0;i<10;++i) {
        float a=-3.47f+.311f*i+.12f*unit(hash32(i+194));
        float k=4.39f+8.13f*unit(hash32(i+553));
        float x=cosf(a),z=sinf(a);
        float phase=k*(pos.x*x+pos.z*z)-sqrtf(9.81f*k)*time+i*1.77f;
        float curvature=-.068f*k*__sinf(phase);
        xx+=x*x*curvature;
        xz+=x*z*curvature;
        zz+=z*z*curvature;
    }
    float gain=.33f*depth;
    float det=(1+xx*gain)*(1+zz*gain)-sq(xz*gain);
    float penumbra=.053f+.011f*depth+4.f*pixel;
    float fold=__expf(-sq(det/penumbra));
    return 1+strength*smoothStep(.27f,1.85f,depth)*(.327f*fold/penumbra-.24f);
}

// Trace the submerged bed through the wavy interface. Direct transmission
// along both paths is spectrally attenuated. At depth only the integrated
// blue-green water-column scattering remains.
__device__ __noinline__ V3 underwater(const World& world,const Sky& sky,const Surface& h,
                                      V3 d,float dt,float footprint) {
    constexpr V3 extinction(.446f,.159f,.119f);
    V3 tr=transmitWater(d,h.normal);
    Ray ray={h.offset(tr),tr};
    Hit hit=trace(world,ray,dt,47.f);
    V3 ambient=sky.ambient*V3(.003f,.035f,.085f)+sky.direct*V3(.00005f,.0008f,.0019f);
    if(hit.instance==NONE) return ambient;
    Surface s=surface(world,ray,hit);
    Material m=evaluate(s,footprint,false,false);
    float dep=fmaxf(.01f,h.p.y-s.p.y);
    V3 tint=expVec(-extinction*hit.t);
    V3 volume=ambient*(V3(1)-expVec(-extinction*(2*hit.t)));
    V3 irradiance=sky.ambient*expVec(-extinction*(1.3f*dep));
    V3 sun=-transmitWater(-sky.sun,V3(0,1,0));
    float nl=saturate(dot(sun,s.normal));
    float path=dep/sun.y;
    V3 crossing=s.p+sun*path;
    // The bottom shadow of a hull includes the submerged keel on the
    // bent segment and the rail, rigging and sail on the solar segment.
    if(sky.preset!=8 && nl>0 && visible(world,s,sun,dt,path,OPAQUE_ONLY) &&
       trace(world,{crossing+V3(0,h.epsilon,0),sky.sun},dt,INF,OPAQUE_ONLY).instance==NONE) {
        float light=focusing(crossing,dep,footprint,dt+world.time);
        light*=sky.sun.y/sun.y*(1-waterFresnel(sky.sun.y));
        irradiance+=expVec(-extinction*path)*sky.direct*((nl/PI)*light);
    }
    return volume+(m.color*tint*irradiance);
}

DEV V3 ocean(const World& world,const Sky& sky,Surface& h,V3 v,Sampler& rng,float dt,
             float footprint,V3& reflection,float& coefficient) {
    Waves w=waves(world,h,v,footprint,dt);
    // At low angles a neighbouring crest hides facets tilted away from
    // the eye. Compress the hidden tail of the reflected elevation into
    // the visible hemisphere instead of aiming every such ray at the quay.
    float nv=saturate(dot(h.ng,v));
    float spread=w.spread;
    V3 visibleN=normalize(w.normal+(v-h.ng*nv)*(sq(spread)/(nv+spread)));
    V3 mirror=reflectRay(-v,visibleN);
    float raw=dot(mirror,h.ng);
    float up=.5f*(raw+sqrtf(sq(raw)+sq(spread*1.7f)));
    mirror=normalize(mirror+(up-raw)*h.ng);
    h.normal=normalize(mirror+v);
    // Sample the slope variance of capillaries shorter than the projected
    // pixel. Retain the resolved normal for the bed, direct light and the
    // filter guide. The unjittered terms preserve motion of the crests.
    V3 delta=disk(rng.pair(6))*(1.52f*w.alpha);
    V3 glossyN=normalize(h.normal+localToWorld(h.ng,delta));
    V3 scatter=reflectRay(-v,glossyN);
    float elevation=dot(scatter,h.ng);
    reflection=normalize(scatter+h.ng*(sqrtf(sq(elevation)+.000083f)-elevation));
    coefficient=(1-w.foam)*waterFresnel(dot(h.normal,v))*smith(up,sq(spread));
    V3 rgb=underwater(world,sky,h,-v,dt,footprint)*(1-w.foam-coefficient);
    if(sky.preset==8) {
        rgb+=lampLight(world,h,v,{},rng,dt,true);
    } else {
        V3 l=sunSample(sky,rng);
        V3 glint=dot(w.normal,v)>0?glossy(w.normal,v,l,w.alpha,V3(.0204f)):V3();
        if((maxcomp(glint)>.0004f || w.foam>0) && visible(world,h,l,dt)) {
            rgb+=sky.direct*(limit(glint,1.67f)*(1-w.foam)+V3(w.foam*.24f*l.y));
        }
    }
    return rgb+sky.ambient*(.8f*w.foam);
}

} // namespace polis::gpu
