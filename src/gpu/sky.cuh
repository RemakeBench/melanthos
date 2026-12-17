#pragma once

#include "trace.cuh"
#include "daylight.hpp"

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
    if(id==10) return {normalize(V3(.302f,.91f,.347f)),{4.84f,4.13f,3.36f},
                       {.142f,.204f,.34f},{.30f,.553f,.93f},id,table,time};
    if(id==9) return {normalize(V3(.98f,.182f,.18f)),{3.02f,1.44f,.60f},
                      {.163f,.148f,.18f},{.343f,.281f,.305f},id,table,time};
    if(id==8) return {normalize(V3(-.96f,-.061f,-.264f)),V3(),
                      {.104f,.096f,.125f},{.054f,.088f,.162f},id,table,time};
    if(id==7) return {normalize(V3(-.412f,.398f,.911f)),{4.24f,2.16f,.628f},
                      {.161f,.151f,.179f},{.202f,.222f,.29f},id,table,time};
    return {morningSun(),{4.92f,3.64f,2.53f},
            {.169f,.217f,.267f},{.26f,.394f,.645f},id,table,time};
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

// Sun-facing marine aerosol. Keep the broad forward peak consistent in
// the near air, the unresolved sea surface and the low solar sky.
DEV float solarGlare(float cosine) {
    float lobe=saturate(.5f+.5f*cosine);
    return fifth(sq(sq(lobe)));
}

// Effective optical length in the sea breeze. The air just inland is
// clearer than the humid banks at the foot of distant hills. At dusk
// the still surface layer reaches closer. Apply the same extinction on
// either side of the transition to the unresolved sea at the horizon.
DEV float hazeDepth(int preset,float distance) {
    if(preset<=6) return .36f+.63f*smoothStep(170,581,distance)+1.36f*smoothStep(581,2380,distance);
    if(preset==8) return .69f+3.23f*smoothStep(224,488,distance);
    if(preset==9) return .93f+.57f*smoothStep(230,670,distance);
    return 1;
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
              (V3(.205f,.043f,-.059f)+V3(1.36f,.273f,.038f)*band)*west*__expf(-elev*1.24f);
        // Desaturated indirect skylight above the earth shadow.
        value+=V3(.108f,.091f,.042f)*smoothStep(.33f,.71f,elev);
    } else {
        value=scattering(d,sun);
        bool low=sky.preset==7 || sky.preset==9;
        if(low) {
            float az=mu*r;
            float glow=__expf(-elev*9)*(.52f+.45f*az);
            value*=V3(.98f,1.05f,.96f);
            value+=V3(.065f,.071f,.097f)+V3(.62f,.274f,.062f)*glow;
            value+=V3(.72f,.255f,.05f)*(__expf(-elev*5)*fifth(saturate(az)));
            if(sky.preset==9)
                value+=V3(.21f,.035f,.031f)*__expf(-elev*2.8f)*(.68f+.32f*az);
            else {
                value+=V3(1.31f,.51f,.052f)*(solarGlare(az)*__expf(-elev*3.9f));
                value+=V3(.055f,.041f,.024f)*smoothStep(.248f,.705f,elev);
            }
        } else {
            float arc=smoothStep(.92f,.14f,elev);
            value*=V3(1.12f,1.21f,1.42f)+V3(.21f,.42f,1.02f)*arc;
            value+=V3(.058f,.055f,.079f)+V3(.001f,.005f,.096f)*arc;
            // Close to the sea, long paths collect the paler, nearly
            // neutral component scattered by salt aerosol.
            value+=V3(.141f,.176f,.326f)*smoothStep(.284f,.049f,elev);
            value+=V3(.143f,.128f,.053f)*smoothStep(.35f,.70f,elev);
            value+=V3(.36f,.306f,.234f)*solarGlare(dot(d,sun));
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
    if(sky.preset==7) {
        // The western bank still sees the sun. Its broad amber return
        // reaches into faces that receive no direct light.
        float west=saturate(dot(d,V3(-.719f,.504f,-.478f)));
        radiance+=V3(1.23f,.99f,.726f)*(fifth(west)*west*smoothStep(.035f,.26f,d.y));
    }
    if(sky.preset==8) {
        // A bank of high cloud to the southwest still catches low
        // amber light above the shaded sea. Broad enough to wrap onto
        // the south walls as well as the westward hillside.
        float bank=saturate(dot(d,V3(-.38f,.319f,.868f)));
        radiance+=V3(.161f,.132f,.112f)*(sq(sq(bank))*smoothStep(.015f,.18f,d.y));
    } else if(d.y>0 && d.y<.24f) {
        // Uneven density along the boundary layer over warm water.
        V3 q=d*V3(6.7f,21.f,6.7f)-V3(.0027f,.00009f,.00082f)*sky.time;
        float drift=fractal(q,3)-.5f;
        float depth=smoothStep(0,.049f,d.y)*smoothStep(.24f,.09f,d.y);
        radiance*=V3(1)+V3(.44f,.37f,.17f)*(drift*depth);
    }
    // Broad eastern sky over the water. Lift upward-facing returns at
    // the stair and cliff without introducing a second solar disc.
    if(sky.preset<=6 || sky.preset==8) {
        float east=saturate(dot(d,V3(.836f,.52f,.17f)));
        radiance+=(sky.preset==8?V3(.123f,.127f,.151f):V3(.352f,.337f,.206f))*
                  (sq(fifth(east))*smoothStep(.115f,.49f,d.y));
    }
    if(d.y<0 && altitude>0) {
        // Continue over the curved sea as individual wave facets become
        // unresolved. Retain the geometric dip even above the mesh edge.
        // Approximate the refracted path by a slightly larger earth.
        float dip2=2*altitude/7410000.f;
        if(d.y*d.y<=dip2) return radiance;
        float distance=2*altitude/(sqrtf(d.y*d.y-dip2)-d.y);
        float visibility=__expf(-distance*.000142f*hazeDepth(sky.preset,distance));
        float gust=noise((d*distance-V3(5.1f,0,1.56f)*sky.time)*V3(.0019f,.001f,.0085f))-.5f;
        V3 reflected=(sky.ambient*V3(.19f,.31f,.56f)+radiance*.064f)*(1+.54f*gust);
        V3 haze=sky.haze;
        if(sky.preset==7 || sky.preset==9)
            haze+=sky.direct*(.082f*sq(saturate(mu)));
        if(sky.preset==7)
            haze+=V3(.76f,.34f,.105f)*solarGlare(mu);
        // The layer of salt mist obscures the surface at tangency. Fade
        // its last visible contrast into the sky across the longest rays.
        float depression=-d.y-sqrtf(dip2);
        float clarity=smoothStep(0,sky.preset==7?.012f:.002f,depression);
        return mix(radiance,mix(haze,reflected,visibility),clarity);
    }
    return radiance;
}

// Rounded, irregular tops. Evaluate a neighbourhood of offset centres
// with finite support, so faces of the generating cells stay continuous.
DEV float cloudPuffs(V3 p) {
    V3 cell(floorf(p.x),floorf(p.y),floorf(p.z));
    V3 f=p-cell;
    constexpr uint32_t X=0x2d39f523u,Y=0xb524ee5bu,Z=0x63074af9u;
    uint32_t key=int(cell.x)*X+int(cell.y)*Y+int(cell.z)*Z;
    float nearest=1;
    #pragma unroll
    for(int i=0;i<8;i++) {
        int x=i&1, y=(i>>1)&1, z=i>>2;
        uint32_t seed=hash32(key+x*X+y*Y+z*Z);
        V3 offset=V3(seed&1023u,(seed>>10)&1023u,seed>>20&1023u)*(.68f/1024)-V3(.34f);
        nearest=fminf(nearest,length2(f-V3(x,y,z)-offset));
    }
    return smoothStep(.43f,.01f,nearest);
}

// The layer of marine cloud rises into separate turrets and erodes at
// their edges. Height z is fractional within the layer. Keep the same
// density field for shadow probes and view rays.
DEV float cloudMass(V3 p,float z,float threshold,bool fine) {
    if(z<=0 || z>=1) return 0;
    float shape=.58f*noise(p)+.42f*noise(p*2.17f+V3(2.7f,.32f,.52f));
    shape-=.23f*sq(z)+.10f*sq(1-z);
    if(shape<threshold-.274f) return 0;
    float edge=fractal(p*V3(10.3f,14.f,10.3f),fine?5:2)-.5f;
    float puffs=cloudPuffs(p*V3(5.55f,7.7f,5.55f)+V3(.42f,.34f,.13f)*edge)-.5f;
    float detail=fine?fractal(p*V3(36.f,37.f,32.f),4)-.5f:0;
    float fill=smoothStep(threshold+.019f,threshold+.046f,shape+.246f*edge+.14f*detail+.137f*puffs);
    return fill*smoothStep(0,.075f,z)*smoothStep(1,.75f,z);
}

// High ice strands at a second wind speed. Bend them in the horizontal
// wind field, then break up the taper with finer turbulent structure.
DEV V3 cirrus(const Sky& sky,Ray ray,V3 clear) {
    float y=ray.d.y;
    float h=fmaxf(0,7280-ray.o.y);
    float t=2*h/(y+sqrtf(y*y+2*h/6371000));
    V3 pos=ray.o+t*ray.d-V3(17.4f,.16f,7.8f)*sky.time;
    V3 p(pos.x+.36f*pos.z,pos.y,.36f*pos.x-pos.z);
    p*=.000235f;
    float field=noise(p*.54f);
    if(field<.46f) return clear;
    p.z+=.41f*noise(p*1.48f)+.35f*field;
    float trails=fractal(p*V3(.76f,1.15f,4.12f),6);
    trails+=.22f*(fractal(p*V3(12.3f,10.7f,23.9f),4)-.5f);
    float feather=smoothStep(.52f,.82f,trails)*smoothStep(.46f,.86f,field);
    float blend=feather*smoothStep(.09f,.34f,y)*smoothStep(.94f,.58f,y);
    V3 light=sky.preset==8?V3(.15f,.074f,.105f):sky.ambient+sky.direct*.31f;
    return mix(clear,light,.16f*blend);
}

// Integrate camera paths through the layer. Trace shorter legs towards
// the sun to distinguish shaded interiors from lit tops and outer rims.
// Secondary rays approximate the same coverage near its centre.
__device__ __noinline__ V3 clouds(const Sky& sky,Ray ray,V3 clear,bool detailed,float shift) {
    bool dusk=sky.preset==8;
    float y=ray.d.y;
    if(detailed && y>.09f && y<.94f) clear=cirrus(sky,ray,clear);
    float mu=dot(sky.sun,ray.d);
    float mask=dusk?smoothStep(.089f,.19f,y)*smoothStep(.4f,.226f,y):
                    smoothStep(.048f,.29f,y)*smoothStep(.79f,.51f,y)*(1-smoothStep(.87f,.97f,mu));
    if(mask<=0) return clear;
    float h=fmaxf(0,1720-ray.o.y);
    float t=2*h/(y+sqrtf(y*y+2*h/6371000));
    V3 wind(5.1f,.17f,1.56f);
    constexpr V3 scale(.00086f,.00128f,.00127f);
    V3 base=(ray.o+t*ray.d-wind*sky.time)*scale+V3(5.02f,1.73f,-2.19f);
    float thickness=dusk?142.f:356.f;
    float path=thickness/(y+t/6371000);
    V3 shear(.20f,0,.09f);
    V3 span=(ray.d*path-shear*thickness)*scale;
    V3 sun=(sky.sun-shear*sky.sun.y)*scale;
    float slope=sky.sun.y/thickness;
    float threshold=dusk?.461f:.732f;
    int steps=detailed?32:1;
    float through=1;
    V3 source;
    for(int i=0;i<steps;i++) {
        // Interleave the strata over the pixel's samples. A fixed set
        // of heights would resolve as parallel ripples at low angles.
        float z=detailed?(i+shift)/steps:.36f;
        V3 p=base+span*z;
        float density=cloudMass(p,z,threshold,detailed);
        if(density<=0) continue;
        float alpha=1-__expf(-density*((dusk?.011f:.0067f)*path/steps));
        float tau=density;
        if(detailed) {
            tau=.56f*cloudMass(p+sun*27,z+slope*27,threshold,false)
               +.94f*cloudMass(p+sun*94,z+slope*94,threshold,false)
               +1.42f*cloudMass(p+sun*211,z+slope*211,threshold,false);
        }
        float lit=__expf(-tau);
        V3 light=dusk ? V3(.022f,.031f,.065f)*(.87f+.53f*z)+
                        V3(.261f,.094f,.047f)*(sq(saturate(mu))*lit*(.63f+.53f*z))
                      : sky.ambient*(.66f+.85f*z)+sky.direct*(.021f+.292f*lit);
        source+=light*(alpha*through);
        through*=1-alpha;
        if(through<.018f) break;
    }
    return mix(clear,clear*through+source,.89f*mask);
}

DEV V3 environment(const Sky& sky,Ray ray,bool detailed,const Sampler& rng) {
    V3 d=ray.d;
    V3 rgb=skyColor(sky,d,ray.o.y);
    if(d.y<0) {
        // A distant seaward horizon beyond the finite terrain mesh.
        float below=smoothStep(.034f,.15f,-d.y);
        return mix(rgb,sky.ambient*V3(.18f,.33f,.44f),below);
    }
    if(detailed && sky.preset!=8 && dot(d,sky.sun)>.9999892f)
        return sky.direct*14500;
    if(d.y>.048f && d.y<.94f) rgb=clouds(sky,ray,rgb,detailed,detailed?rng.pair(7).x:0);
    return rgb;
}

// Low-frequency return from the sea to nearby hulls, sails and stone.
// Use the geometric wave slope on this leg. The Fresnel weight transfers
// energy from subsurface scatter to the sky towards grazing incidence.
// Leave the small waves, foam and specular sun to the primary path.
__device__ __noinline__ V3 seaBounce(const Sky& sky,const Surface& h,V3 d,float fresnel) {
    V3 reflection=reflectRay(d,h.ng);
    V3 below=sky.ambient*V3(.14f,.28f,.39f);
    below+=sky.direct*(saturate(sky.sun.y)*V3(.012f,.049f,.066f));
    if(reflection.y<=0) return below;
    return mix(below,skyColor(sky,reflection),fresnel);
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
    path*=hazeDepth(sky.preset,distance);
    V3 tr=expVec(-path*V3(.000131f,.000162f,.000211f));
    float forward=fifth(saturate(dot(ray.d,sky.sun)));
    V3 color=sky.haze+forward*(sky.preset==8 ? V3(.021f,.024f,.033f) : sky.direct*.18f);
    if(sky.preset==7 || sky.preset==9)
        color+=sky.direct*(.082f*sq(saturate(dot(ray.d,sky.sun))));
    if(sky.preset==7)
        color+=V3(.76f,.34f,.105f)*solarGlare(dot(ray.d,sky.sun));
    return {tr,(V3(1)-tr)*color};
}

// Intersect a wind-sheared, tapering square frustum before evaluating
// the scalar field. Clip to the actual hit distance, including a hand,
// roof edge or tongue of flame inside the volume.
DEV void clipSmoke(float origin,float slope,float& near,float& far) {
    float t=-origin*reciprocal(slope);
    if(slope>0) far=fminf(far,t);
    else near=fmaxf(near,t);
}

// The air just above a fire is nearly still. As it mixes with the sea
// breeze the curl spreads, the centre bends downwind and vortices grow.
// Use a material height coordinate so a fold rises through consecutive
// frames. The fine rolls follow the same flow as the large structures.
__device__ __noinline__ float smokeDepth(const Plume& p,V3 origin,V3 dir,float time,
                                        float near,float far) {
    float tau=0;
    float scale=fminf(1,p.height*.17f);
    // Narrow pinched jets mix faster than a broad, slow bed of coals.
    float spread=.103f+.023f*__sinf(p.phase);
    float rise=time*(2.26f+spread*7.6f+.57f*__sinf(1.33f*p.phase));
    float t=near;
    for(int j=0;j<128 && t<far;++j) {
        float dt=fminf(far-t,.46f*(p.radius+spread*fmaxf(0,origin.y+t*dir.y)));
        V3 a=origin+dir*(t+.5f*dt);
        t+=dt;
        float u=a.y/p.height, r=p.radius+spread*a.y;
        V3 b=(a-p.drift*(u*(.24f+.76f*u)))/r;
        if(b.x*b.x+b.z*b.z>8.41f) continue;
        float s=9.1f*__logf(1+.46f*a.y/scale)-rise+p.phase;
        V3 pos(p.phase,.43f*s,1.73f*p.phase+.076f*rise);
        float jet=smoothStep(0,fminf(.62f,p.height*.16f),a.y);
        b.x-=(noise(pos)-.5f)*2.98f*jet;
        b.z-=(noise(pos+V3(4.87f))-.5f)*2.84f*jet;
        b.y=.71f*s;
        Noise roll=noiseGrad(b*.92f+V3(p.phase));
        V3 warp=b+(.15f+.38f*jet)*cross(roll.grad,V3(.41f,1,.63f));
        float xz=sq(warp.x)+sq(warp.z);
        float fine=fractal(warp*2.79f,3);
        float puff=1+jet*(.082f+1.11f*(noise(pos+V3(2.16f))-.5f));
        float density=__expf(-xz*1.41f/sq(puff));
        float billow=smoothStep(.39f,.77f,.71f*roll.value+1.03f*fine-.37f);
        density*=.085f+mix(.61f+.67f*fine,2.77f*billow,jet);
        tau+=density*(dt/r)*smoothStep(1,.21f,u)*smoothStep(0,.44f*p.radius,a.y);
    }
    return tau*p.density;
}

__device__ __noinline__ Medium smoke(const World& world,const Sky& sky,Ray ray,float distance) {
    float tau=0;
    V3 glow;
    for(int i=0;i<world.plumeCount;++i) {
        const Plume& p=world.plumes[i];
        bool lamplight=p.phase<0;
        if(lamplight && sky.preset!=8) break;
        V3 origin=ray.o-p.base;
        V3 half=(p.drift+V3(0,p.height,0))*.5f;
        V3 ref=half-origin;
        float t=clamp(dot(ref,ray.d),0,distance);
        if(length2(ref-ray.d*t)>sq(.85f*p.height+3*p.radius)) continue;
        if(lamplight || p.height<.6f) {
            // Local warm scattering from the oil-rich smoke. Integrate
            // a short, tapered core around the flame in world metres.
            float k=lamplight?p.height/2.62f:.268f;
            V3 c=V3(0,.162f*k,0)-origin;
            float proj=dot(c,ray.d);
            V3 delta=ray.d*proj-c;
            float d2=length2(delta)/sq(k);
            float attenuation=smoothStep(0,.58f,proj)*smoothStep(-.12f,.48f,distance-proj);
            attenuation*=smoothStep(-.44f,-.04f,delta.y/k);
            float gust=1+.127f*__sinf(13.2f*world.time+p.base.x*.7f+p.base.z*1.27f);
            // A hot pocket above the much larger quay bowls makes the
            // flame read separately from its path of light on the sea.
            float strength=lamplight?.104f:.22f;
            float centre=p.radius>.12f?.59f*__expf(-d2*17.f):0;
            glow+=V3(1,.244f,.023f)*(strength*gust*attenuation*
                (__expf(-d2*5.3f)+.11f*__expf(-d2*1.6f)))+
                V3(1,.396f,.068f)*(centre*gust*attenuation);
        }
        V3 shear=p.drift*(.61f/p.height);
        V3 a=origin-shear*origin.y,b=ray.d-shear*ray.d.y;
        float near=0,far=distance;
        clipSmoke(-a.y,-b.y,near,far);
        clipSmoke(a.y-p.height,b.y,near,far);
        float base=2.9f*p.radius+.467f*a.y, slope=.467f*b.y;
        clipSmoke(a.x-base,b.x-slope,near,far);
        clipSmoke(-a.x-base,-b.x-slope,near,far);
        clipSmoke(a.z-base,b.z-slope,near,far);
        clipSmoke(-a.z-base,-b.z-slope,near,far);
        if(near<far) tau+=smokeDepth(p,origin,ray.d,world.time,near,far);
    }
    float tr=__expf(-tau);
    float mu=saturate(dot(sky.sun,ray.d));
    V3 source=sky.preset==8?sky.ambient*.638f:sky.ambient*1.25f+sky.direct*(.114f+.061f*mu*mu);
    return {V3(tr),source*(1-tr)+glow};
}

} // namespace polis::gpu
