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
    if(id==10) return {normalize(V3(.22f,.91f,.373f)),{4.48f,3.96f,3.32f},
                       {.142f,.204f,.34f},{.30f,.553f,.93f},id,table,time};
    if(id==9) return {normalize(V3(.98f,.182f,.18f)),{3.02f,1.44f,.60f},
                      {.163f,.148f,.18f},{.343f,.281f,.305f},id,table,time};
    if(id==8) return {normalize(V3(-.96f,-.061f,-.264f)),V3(),
                      {.085f,.083f,.116f},{.084f,.105f,.191f},id,table,time};
    if(id==7) return {normalize(V3(-.91f,.354f,.48f)),{3.84f,2.27f,.93f},
                      {.16f,.151f,.177f},{.218f,.239f,.302f},id,table,time};
    return {normalize(V3(.92f,.709f,.207f)),{4.58f,3.53f,2.54f},
            {.153f,.221f,.319f},{.304f,.516f,.817f},id,table,time};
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
        float west=powf(saturate(mu),7)*sq(1-elev);
        float band=__expf(-elev*8);
        value=V3(.029f,.037f,.095f)+V3(.038f,.04f,.021f)*__expf(-elev*4)+
              (V3(.205f,.043f,-.059f)+V3(1.36f,.359f,.073f)*band)*west*__expf(-elev*1.24f);
        // Desaturated indirect skylight above the earth shadow.
        value+=V3(.069f,.061f,.023f)*sq(sq(elev));
    } else {
        value=scattering(d,sun);
        bool low=sky.preset==7 || sky.preset==9;
        if(low) {
            float az=mu*r;
            float glow=__expf(-elev*9)*(.52f+.45f*az);
            value*=V3(.98f,1.05f,.96f);
            value+=V3(.065f,.071f,.097f)+V3(.62f,.274f,.062f)*glow;
            value+=V3(.72f,.255f,.05f)*(__expf(-elev*5)*sq(saturate(az)));
            if(sky.preset==9)
                value+=V3(.21f,.035f,.031f)*__expf(-elev*2.8f)*(.68f+.32f*az);
        } else {
            float arc=smoothStep(.92f,.14f,elev);
            value*=V3(1.12f,1.21f,1.42f)+V3(.21f,.42f,1.02f)*arc;
            value+=V3(.058f,.055f,.079f)+V3(.001f,.005f,.096f)*arc;
        }
    }
    table[x+y*SKY_W]=value;
}

DEV V3 skyColor(const Sky& sky,V3 d,float altitude=0) {
    float a=d.x*d.x+d.z*d.z,b=1-sq(sky.sun.y);
    float mu=clamp((sky.sun.x*d.x+sky.sun.z*d.z)*rsqrtf(fmaxf(1.e-9f,a*b)),-1,1);
    float x=(SKY_W-1)*(.5f+.5f*mu), y=(SKY_H-1)*sqrtf(saturate(d.y));
    int i=min(int(x),SKY_W-2), j=min(int(y),SKY_H-2);
    const V3* p=sky.table+i+j*SKY_W;
    V3 radiance=mix(mix(p[0],p[1],x-i),mix(p[SKY_W],p[SKY_W+1],x-i),y-j);
    if(d.y<0 && altitude>0) {
        // Continue over the curved sea as individual wave facets become
        // unresolved. Retain the geometric dip even above the mesh edge.
        float dip2=2*altitude/6371000.f;
        if(d.y*d.y<=dip2) return radiance;
        float distance=2*altitude/(sqrtf(d.y*d.y-dip2)-d.y);
        float visibility=__expf(-distance*.000142f);
        float gust=noise((d*distance-V3(5.1f,0,1.56f)*sky.time)*V3(.0019f,.001f,.0085f))-.5f;
        V3 reflected=(sky.ambient*V3(.19f,.31f,.56f)+radiance*.064f)*(1+.54f*gust);
        V3 haze=sky.haze;
        if(sky.preset==7 || sky.preset==9)
            haze+=sky.direct*(.082f*sq(saturate(mu)));
        return mix(haze,reflected,visibility);
    }
    return radiance;
}

// A wind-sheared field of fair-weather cloud. Integrate through a thin
// shell over the curved surface. A single centre sample on rough bounces
// and reflected paths approximates the same layer. The sun-facing density
// gradient estimates exposure of each part of the cloud to direct light.
__device__ __noinline__ V3 clouds(const Sky& sky,Ray ray,V3 clear,bool detailed) {
    bool dusk=sky.preset==8;
    float y=ray.d.y;
    float h=fmaxf(0,1850-ray.o.y);
    float t=2*h/(y+sqrtf(y*y+2*h/6371000));
    V3 wind(5.1f,.17f,1.56f);
    constexpr V3 scale(.00086f,.0011f,.00127f);
    V3 center=(ray.o+t*ray.d-wind*sky.time)*scale+V3(5.02f,1.73f,-2.19f);
    V3 span=(ray.d*(120.f/y)-V3(48.f,0,19.f))*scale;
    float threshold=dusk?.566f:.776f;
    if(dusk) span*=.52f;
    float mu=dot(sky.sun,ray.d);
    float mask=dusk?smoothStep(.105f,.214f,y)*smoothStep(.47f,.214f,y):
                    smoothStep(.12f,.348f,y)*smoothStep(.82f,.47f,y)*(1-smoothStep(.87f,.97f,mu));
    if(mask<=0) return clear;
    int steps=detailed?5:1;
    float through=1;
    V3 source;
    for(int i=0;i<steps;i++) {
        float z=(i+.5f)/steps-.5f;
        V3 p=center+span*z;
        Noise base=noiseGrad(p);
        float mass=base.value*.59f+.41f*noise(p*2.2f+V3(2.7f,.32f,.52f))-.32f*z*z;
        // Even at maximum amplitude the five remaining octaves cannot
        // bridge a gap of .25. Skip empty regions without a popping edge.
        if(mass<threshold-.25f) continue;
        float fine=fractal(p*(dusk?9.1f:5.3f),detailed?5:2);
        float cover=mass+.44f*(fine-.5f);
        float density=smoothStep(threshold-.015f,threshold+(dusk?.084f:.158f),cover);
        float alpha=1-__expf(-density*((dusk?3.3f:2.25f)/steps));
        float lit=saturate(.50f+.81f*z-.59f*dot(sky.sun,base.grad)+.57f*(fine-.5f));
        V3 light=dusk ? V3(.033f,.038f,.073f)+V3(.32f,.11f,.044f)*(sq(saturate(mu))*lit*(1-.72f*density))
                      : sky.ambient+sky.direct*(.066f+.206f*lit+.126f*(1-density));
        source+=light*(alpha*through);
        through*=1-alpha;
    }
    return mix(clear,clear*through+source,.89f*mask);
}

DEV V3 environment(const Sky& sky,Ray ray,bool detailed) {
    V3 d=ray.d;
    V3 rgb=skyColor(sky,d,ray.o.y);
    if(d.y<0) {
        // A distant seaward horizon beyond the finite terrain mesh.
        float below=smoothStep(.034f,.15f,-d.y);
        return mix(rgb,sky.ambient*V3(.18f,.33f,.44f),below);
    }
    if(detailed && sky.preset!=8 && dot(d,sky.sun)>.9999892f)
        return sky.direct*14500;
    if(d.y>.06f && d.y<.82f) rgb=clouds(sky,ray,rgb,detailed);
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
    V3 tr=expVec(-path*V3(.000131f,.000162f,.000211f));
    float forward=fifth(saturate(dot(ray.d,sky.sun)));
    V3 color=sky.haze+forward*(sky.preset==8 ? V3(.12f,.045f,.028f) : sky.direct*.18f);
    if(sky.preset==7 || sky.preset==9)
        color+=sky.direct*(.082f*sq(saturate(dot(ray.d,sky.sun))));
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
