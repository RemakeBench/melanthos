#pragma once

#include "common.cuh"

namespace polis::gpu {

// The harmonic sum is bounded by 0.328 m, or 0.402 m with crest
// sharpening. Allow an additional 0.168 m for the vessel pressure trains.
constexpr float SEA_EXCURSION=.57f;

// Height and its two analytic derivatives. This is the geometry shared by
// clay, transmission, reflection, shadow and path rays. Shorter waves ride
// on its tangent plane in sea.cuh.
struct Swell {
    float height=0;
    V3 gradient;

    DEV void gravity(V3 p,float time,float kx,float kz,float amplitude,float offset) {
        float omega=sqrtf(9.81f*sqrtf(kx*kx+kz*kz));
        float s,c;
        __sincosf(kx*p.x+kz*p.z+offset-omega*time,&s,&c);
        height+=amplitude*s;
        gradient+=V3(kx,0,kz)*(amplitude*c);
    }
};

DEV float lee(V3 p) {
    return smoothStep(173,130,fabsf(p.x))*smoothStep(294,229,p.z)*
           (.61f+.39f*smoothStep(244,181,p.z));
}
DEV float easeDerivative(float a,float b,float x) {
    float t=saturate((x-a)/(b-a));
    return 6*t*(1-t)/(b-a);
}

DEV bool rowing(const Wake& w) {
    return fabsf(w.width-3.016f)<.01f && fabsf(w.length-27.2f)<.01f;
}

// Same forefoot and shoulder as the wash in sea.cuh. The aft end is
// continued at the angle of the wave leaving the ship's side.
DEV float bowProfile(float u,float& flank) {
    float a=fmaxf(u,.47f);
    float k=a*a;
    flank=u<.47f?.36f:2.49f/9.5f*(.88f+2.24f*k)*a;
    return .105f+2.49f*(1-.44f*k-.56f*k*k)+.36f*9.5f*(a-u);
}

// Integrate a raised leading shoulder, trough and smaller return as a
// damped pressure train. The sides are phased by the vessel, so the
// visible waterline climbs the stem at the same place as the foam.
DEV void pressure(Swell& sea,float q,V3 dq,float k,float width,float amplitude) {
    float s,c;
    __sincosf(k*q,&s,&c);
    float envelope=amplitude*__expf(-sq(q/width));
    sea.height+=envelope*c;
    sea.gradient-=dq*((k*s+2*q*c/sq(width))*envelope);
}

struct OarRow {
    int limit;
    float stagger,h,reach,L,depth;
    DEV OarRow(int k):limit(k==2?15:13),stagger(.413f-.31f*k),
        h(k==0?.43f:(k==1?1.035f:1.655f)),reach(k==0?1.596f:(k==1?2.042f:2.565f)),
        L(k==0?3.06f:(k==1?3.18f:3.34f)),depth(.75f*h/(L-.75f)) {}
    DEV float angle(float base,int i,int k,float d) const {
        return base+.0017f*i+.007f*d+.029f*__sinf(3.1f*i+5.2f*k+1.33f*d);
    }
    DEV float plunge(float c) const { return .5f*c*((depth+.228f)+(depth-.228f)*c); }
};

// The three tiers have different lengths and fulcrum heights. Displace
// the incident surface locally at each wet blade. Only the nearest blade
// on each tier can affect the sample. During recovery the ridge dies away.
DEV void bladePush(Swell& sea,V3 along,V3 side,float x,float z,float d,float time) {
    if(x< -14.48f || x>14.48f || z<2.94f || z>6.12f) return;
    float base=time*(TAU/2.4f);
    float sa,ca; __sincosf(base,&sa,&ca);
    if(ca<-.55f) return;
    float surface=sea.height;
    #pragma unroll 1
    for(int k=0;k<3;++k) {
        OarRow row(k);
        float t0=saturate((row.h-surface)/(row.h+row.plunge(ca)));
        int i=__float2int_rn((x-row.stagger+.828f*sa*t0)/.858f);
        if(i < -row.limit || i>row.limit) continue;
        float s,c; __sincosf(row.angle(base,i,k,d),&s,&c);
        float plunge=row.plunge(c);
        float wet=smoothStep(0,.066f,surface+plunge);
        if(wet==0) continue;
        float dy=row.h+plunge,dx=-.828f*s,dz=sqrtf(sq(row.L)-sq(dx)-sq(dy));
        float t=(row.h-surface)/dy;
        float ax=x-row.stagger-.858f*i-dx*t+.047f;
        float az=z-row.reach-dz*t;
        float r=sqrtf(sq(ax)+sq(az)+.0001f);
        pressure(sea,r,(along*ax+side*az)/r,13,.166f,.038f*wet);
    }
}

DEV void displaceWake(Swell& sea,Wake w,V3 p,float time) {
    V3 d=p-w.stern-time*w.velocity;
    if(fmaxf(fabsf(d.x),fabsf(d.z))>fmaxf(35,1.24f*w.length)) return;
    float speed=length(w.velocity);
    if(speed<.032f || w.width<=0 || w.length<=0) return;
    V3 along=w.velocity/speed,side(-along.z,0,along.x);
    float x=dot(d,along),z=dot(d,side);
    float bank=signNZ(z);
    side*=bank;
    z=fabsf(z);
    bool galley=rowing(w);
    if(galley) bladePush(sea,along,side,x-16.446f,z,bank,time);
    if(x< -w.length || z>.7f*w.width+.35f*fmaxf(-x,0)+3) return;
    float k=9.81f/fmaxf(.93f,speed*speed);
    float strength=smoothStep(0,1.58f,sqrtf(speed));
    if(x>0 && !galley) {
        float scale=w.width/5.76f;
        float u=(x/scale-9.34f)/9.5f;
        if(u<-.65f || u>1.098f) return;
        float flank;
        float q=z-scale*bowProfile(u,flank)-.104f;
        float fade=smoothStep(-.65f,.49f,u)*smoothStep(1.098f,.978f,u);
        pressure(sea,q,side+along*flank,k,.61f,.094f*strength*fade);
    }
    if(x>1.62f) return;
    // At the galley's stern each quarter rudder cuts a second small wake.
    if(galley && x> -4) {
        float reach=.658f-x;
        float fade=smoothStep(-.29f,.05f,reach)*smoothStep(4.65f,.25f,reach);
        pressure(sea,z-2.22f-.24f*reach,side+along*.24f,11,.25f,.033f*fade);
    }
    float width=w.width*.44f+.345f*fmaxf(0,-x);
    float f=saturate((1.8f-x)/3.99f);
    float radius=width*(.16f+.84f*f*f*(3-2*f));
    float dr=1.264f*width*f*(1-f)+(x<0?.345f*radius/width:0);
    float fade=smoothStep(1.62f,.32f,x)*smoothStep(-w.length,-.05f*w.length,x);
    pressure(sea,z-radius,side+along*dr,k,.74f+.018f*fabsf(x),.067f*strength*fade);
    pressure(sea,x,along,k,3,.039f*strength*fade*__expf(-sq(z/(.24f*w.width))));
}

// Reject distant wake records once for the whole clipped segment. The
// first 32 use a bit mask. Any more remain eligible unconditionally.
DEV uint32_t wakeCandidates(const World& world,V3 origin,V3 d,float length,float time) {
    uint32_t mask=0;
    for(int i=0;i<world.wakeCount && i<32;++i) {
        Wake w=world.wakes[i];
        V3 offset=w.stern+time*w.velocity-origin;
        V3 closest=offset-d*clamp(dot(offset,d),0,length);
        float envelope=sq(w.length)+sq(.7f*w.width+.35f*w.length+3);
        float reach=rowing(w)?35.f:3.68f*w.width;
        if(length2(closest)<fmaxf(sq(reach),envelope)+1) mask|=1u<<i;
    }
    return mask;
}

DEV Swell swellAt(const World& world,V3 p,float time,uint32_t mask) {
    Swell sea;
    // Crossing groups from offshore, with shorter, oblique return trains.
    // Wavelengths 1.05 to 18 m. Their phases are absolute world phases.
    sea.gravity(p,time,-.152f,-.316f,.086f,1.37f);
    sea.gravity(p,time, .219f,-.427f,.062f,4.14f);
    sea.gravity(p,time,-.504f,-.516f,.042f,5.01f);
    sea.gravity(p,time, .892f,-.144f,.038f,2.53f);
    sea.gravity(p,time,-.035f,-1.22f,.032f,.571f);
    sea.gravity(p,time,-1.37f, .734f,.021f,3.99f);
    sea.gravity(p,time,-.707f,-2.02f,.019f,2.98f);
    sea.gravity(p,time, 2.27f,-1.68f,.013f,4.75f);
    sea.gravity(p,time,-3.93f,-1.62f,.009f,1.54f);
    sea.gravity(p,time, .903f,-5.87f,.006f,3.76f);
    // Second harmonic sharpens the peaks without changing mean sea level.
    float open=smoothStep(173,130,fabsf(p.x));
    float leeMouth=smoothStep(294,229,p.z);
    float leeQuay=.61f+.39f*smoothStep(244,181,p.z);
    float exposure=1-.748f*open*leeMouth*leeQuay;
    float sx=easeDerivative(173,130,fabsf(p.x))*signNZ(p.x)*leeMouth*leeQuay;
    float sz=open*(easeDerivative(294,229,p.z)*leeQuay+.39f*leeMouth*easeDerivative(244,181,p.z));
    sea.gradient*=exposure*(1+1.48f*sea.height);
    sea.height+=.74f*(sq(sea.height)-.009f);
    sea.gradient-=V3(sx,0,sz)*(.748f*sea.height);
    sea.height*=exposure;
    while(mask) {
        int i=__ffs(mask)-1;
        mask&=mask-1;
        displaceWake(sea,world.wakes[i],p,time);
    }
    for(int i=32;i<world.wakeCount;++i) displaceWake(sea,world.wakes[i],p,time);
    return sea;
}

// Clip to the proxy footprint and the narrow excursion of the interface.
// The steepest rays have one root. At grazing incidence step in ray order
// to the first crossing. Estimate travel from local tilt and curvature,
// shorten the step near a pressure ridge, then refine inside the bracket.
// Work in metres from the slab entry so remote islands retain precision.
__device__ __noinline__ bool seaCrossing(const World& world,Ray ray,V3 inv,float dt,
                                        float& stop,float& dx,float& dz) {
    const Node& box=world.blas[world.instances[world.seaInstance].root];
    V3 lo(box.lo.x,-SEA_EXCURSION,box.lo.z),hi(box.hi.x,SEA_EXCURSION,box.hi.z);
    V3 a=(lo-ray.o)*inv,b=(hi-ray.o)*inv;
    float start=fmaxf(maxcomp(minv(a,b)),.000026f);
    float end=fminf(mincomp(maxv(a,b)),stop);
    if(start>=end) return false;
    V3 origin=ray.o+ray.d*start;
    float limit=end-start;
    float time=world.time+dt;
    float lateral=sq(ray.d.x)+sq(ray.d.z);
    uint32_t mask=wakeCandidates(world,origin,ray.d,limit,time);
    float t=0,sign=0,previous=0,far=limit;
    bool bracketed=false;
    #pragma unroll 1
    for(int i=0;i<84;++i) {
        V3 p=origin+ray.d*t;
        Swell sea=swellAt(world,p,time,mask);
        float y=p.y-sea.height;
        if(i==0) sign=signNZ(y);
        float f=sign*y;
        float closing=sign*(dot(ray.d,sea.gradient)-ray.d.y);
        if(fabsf(f)<.000012f || (bracketed && far-previous<.00004f)) {
            stop=start+t;
            dx=sea.gradient.x; dz=sea.gradient.z;
            return true;
        }
        if(f<0) {
            far=t; bracketed=true;
        } else {
            if(t>=limit) return false;
            previous=t;
        }
        if(bracketed) {
            float next=closing>.0001f?t+f/closing:(far+previous)*.5f;
            t=next>previous && next<far ? next : (far+previous)*.5f;
        } else {
            // A quadratic lower bound becomes a Newton step for vertical
            // rays. Bound work at the horizon by increasing stride only
            // after the nearby peaks have been tested.
            float curvature=(mask?6.85f:1.36f)*lateral;
            float radical=sqrtf(sq(closing)+2*curvature*f);
            float step=closing>0?2*f/(radical+closing):(radical-closing)/fmaxf(.00001f,curvature);
            step=fmaxf(step,f/((mask?1.41f:.61f)*sqrtf(lateral)+fabsf(ray.d.y)));
            if(i>31) step=fmaxf(step,(limit-t)/fmaxf(1,53-i));
            t=fminf(limit,t+fmaxf(.00007f,step));
        }
    }
    return false;
}
} // namespace polis::gpu
