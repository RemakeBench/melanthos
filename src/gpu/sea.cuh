#pragma once

#include "lighting.cuh"

namespace polis::gpu {

struct Waves {
    V3 normal,lip;
    float alpha,foam,spread,breaking;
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

// The moving galley is the only oared wake record. Use its frame and
// the stroke, row spacing and fulcrums in world/galleys.cpp. Three
// impulses per blade stay in the water as the hull moves past them.
__device__ __noinline__ void oarWash(V3 p,float time,float pixel,float x,float z,
                                    V3 forward,V3 side,V3& slope,float& foam) {
    float d=signNZ(z);
    z=fabsf(z);
    if(z<2.23f || z>7.14f || x<-18.6f || x>15.1f) return;
    side*=d;
    float rate=TAU/2.4f,angle=time*rate;
    Noise clump=field(p+V3(.06f,.43f,-.09f)*time,6.7f,pixel);
    Noise fizz=field(p+V3(.07f,.27f,-.13f)*time,38.f,pixel);
    float breakup=.045f*(clump.value-.5f)+.024f*(fizz.value-.5f);
    float churn=0;
    #pragma unroll 1
    for(int k=0;k<3;++k) {
        OarRow row(k);
        float h=row.h,reach=row.reach,L=row.L,stagger=row.stagger;
        // Only the nearby rows can influence this patch. Include the
        // aft drift of a release ring relative to the pin.
        int centre=__float2int_rn((x-stagger+1.28f)/.858f);
        #pragma unroll 1
        for(int i=centre-3;i<=centre+4;++i) {
            if(i < -row.limit || i>row.limit) continue;
            float a=row.angle(angle,i,k,d);
            float u=x-stagger-.858f*i;
            float curl=row.curl(i,k,d);
            float s,c; __sincosf(a,&s,&c);
            float plunge=row.plunge(c);
            if(plunge+p.y>0) {
                float dx=-.828f*s,dy=h+plunge,dz=sqrtf(L*L-dx*dx-dy*dy);
                float t=(h-p.y)/dy;
                float ax=u-dx*t,az=z-reach-dz*t;
                // Pressure lip at the actual intersection of the blade
                // with the swell, trailing back over the buried toe.
                float f=clamp((ax*dx+az*dz)/(dx*dx+dz*dz),0,1-t);
                ax+=.058f-f*dx; az-=f*dz;
                float r=sqrtf(ax*ax+az*az+.0001f);
                float q=r+breakup;
                float front=smoothStep(0,.069f,plunge+p.y)*smoothStep(.166f,.032f,q);
                float push=.213f*cosf(33*q-2.64f)*front*smoothStep(.15f,.04f,pixel);
                slope+=(forward*ax+side*az)*(push/r);
                churn=fmaxf(churn,front*(.68f-.34f*ax/r)*row.load(curl,time,k));
            }
            // Shear each submerged path into several broken crescents.
            // Vorticity and bubbles diminish through the feather.
            #pragma unroll
            for(int j=-1;j<=1;++j) {
                OarTrail trail(row,a,u,z,j,curl);
                if(trail.life<=0 || fabsf(trail.x)>1.34f || fabsf(trail.z)>1.56f) continue;
                float age=trail.age;
                float ax=trail.x,az=trail.z;
                float scale=.84f+.115f*curl;
                float r=sqrtf(ax*ax+sq(scale*az)+.0001f);
                float edge=r-trail.rim(curl)+2.42f*breakup;
                float fade=trail.life*(j==1?.81f:(j==0?.77f:.49f))*row.load(curl,time-age,k);
                float ring=fade*__expf(-sq(edge/(.104f+.069f*age)));
                slope+=(forward*ax+side*az*sq(scale))*(.205f*ring*sinf(edge*26.f)/r);
                float roll=__sinf(23*r-5.8f*age+curl);
                float streak=smoothStep(.16f+.068f*age,.025f,fabsf(edge-.061f*roll));
                float swirl=smoothStep(.18f+.27f*age,.01f,r+1.82f*breakup);
                float lift=clamp(.54f+.34f*roll+.34f*curl-.21f*ax/r,.22f,1.16f);
                churn=fmaxf(churn,lift*fade*(.68f*streak+.39f*swirl));
            }
        }
    }
    slope+=(clump.grad*.18f+fizz.grad*.28f)*churn;
    float spray=field(p+V3(.082f,.62f,-.066f)*time,181.f,pixel).value;
    float aerated=smoothStep(.44f,.83f,fizz.value+.62f*(clump.value-.5f)+.57f*(spray-.5f));
    foam=fmaxf(foam,saturate(churn*(.036f+.81f*aerated)*(.61f+.77f*clump.value)));
}

// Stretch the edges of air pockets along the flow. Smaller bubbles
// break those thin edges. As a filament narrows below a pixel leave
// its mean coverage, avoiding both a solid ridge and distant flicker.
DEV float foamThreads(V3 p,V3 forward,float eddy,float time,float pixel,Noise& grain) {
    V3 q=p-forward*(.56f*dot(p,forward));
    q.y=.13f*time;
    Noise fold=field(q,2.63f,pixel);
    V3 across(-forward.z,0,forward.x);
    q+=across*(.29f*eddy+.116f*(fold.value-.5f))+.051f*fold.grad;
    grain=field(q,7.67f,pixel);
    float fine=field(q,24.2f,pixel).value-.5f;
    float pores=field(p,91.f,pixel).value-.5f;
    float sheet=fold.value+.233f*(grain.value-.5f)+.152f*fine;
    float cell=grain.value+.263f*fine+.149f*pores;
    float strands=smoothStep(.046f,.007f,fabsf(sheet-.52f));
    float bubbles=smoothStep(.063f,.009f,fabsf(cell-.46f));
    float skin=saturate(strands+.87f*bubbles*smoothStep(.16f,.57f,sheet));
    float tears=smoothStep(.22f,.69f,.46f+fine+.75f*pores);
    float threads=skin*(.19f+.87f*tears);
    return mix(threads,.145f,smoothStep(.015f,.108f,pixel));
}

__device__ __noinline__ void sternWash(const World& world,V3 p,float time,float pixel,V3& slope,float& foam) {
    for(int i=0;i<world.wakeCount;++i) {
        Wake w=world.wakes[i];
        if(w.length<=0 || w.width<=0 || length2(w.velocity)<.001f) continue;
        V3 forward=normalize(w.velocity);
        V3 d=p-w.stern-time*w.velocity;
        float t=-dot(d,forward),u=t/fmaxf(1,w.length);
        bool galley=rowing(w);
        if(t<-(galley?GALLEY_REACH:3.62f*w.width) || u>1) continue;
        V3 side(-forward.z,0,forward.x);
        float offset=dot(d,side);
        if(galley) oarWash(p,time,pixel,-t-16.446f,offset,forward,side,slope,foam);
        float bank=signNZ(offset),z=fabsf(offset);
        side*=bank;
        float scale=w.width/5.76f;
        bool bow=t< -(galley?26.59f:5.97f*scale);
        if(!bow && t< -1.65f) continue;
        if(z>w.width*.58f+.345f*fmaxf(t,0)+3.6f) continue;
        float speed=length(w.velocity),way=smoothStep(.16f,1.52f,speed);
        // Pull the bubble field into filaments with the local return flow.
        V3 drift=p-forward*(.21f*time);
        float eddy=fractal(drift*.96f+V3(0,time*.19f,0),3)-.5f;
        Noise grain;
        float bubbles=foamThreads(drift,forward,eddy,time,pixel,grain);
        float resolved=smoothStep(.24f,.047f,pixel);
        if(bow) {
            BowWave wave(galley,forward,side,p,time,scale,speed,-t,z,bank);
            float q=wave.q+.422f*eddy;
            float lip=__expf(-sq(q/(.146f+.217f*way)));
            float breaking=smoothStep(.49f,1.01f,wave.energy+.63f*eddy);
            float crest=(.041f+.95f*breaking)*lip*wave.energy*(.142f+.79f*way);
            if(wave.following>0) {
                float gap=wave.outer+.31f*eddy;
                float line=__expf(-sq(gap/.204f))*wave.outerHeight;
                crest+=wave.following*(lip*.147f*wave.energy+line*6.45f);
                slope+=(grain.grad+wave.outerNormal*__sinf(gap*21))*line*(2.23f*resolved);
            }
            foam=fmaxf(foam,saturate(crest*(.008f+1.52f*bubbles)));
            slope+=(grain.grad*.27f+wave.normal*(.147f*__sinf(q*28.f)))*lip*wave.energy*resolved;
            continue;
        }
        if(t<6.34f) {
            SteeringWash steer(galley,scale,speed,bank,time,p,-t,z,p.y);
            float q=steer.across+.26f*eddy;
            float edge=fabsf(q)-.122f-.073f*steer.aft;
            float width=.094f+.048f*steer.aft;
            float shed=__expf(-sq(edge/width))*(.69f+.38f*steer.pulse*signNZ(q));
            float boil=__expf(-sq(q/.187f)-sq((steer.aft+.11f)/.57f));
            float wash=steer.fade*(boil+1.23f*shed)*(.31f+.84f*way);
            if(steer.peel>0) {
                float roll=q-.231f-.208f*steer.aft+.034f*steer.pulse;
                wash+=steer.peel*__expf(-sq(roll/.228f))*(.51f+.58f*way);
            }
            foam=fmaxf(foam,saturate(wash*(1.13f*bubbles+.014f)));
            slope+=(grain.grad*.22f+forward*(.26f*steer.pulse))*wash*resolved;
        }
        SternWave wave(w,galley,speed,p,time,-t,z,bank);
        float q=wave.edge+eddy*(.76f+1.43f*u);
        float edge=q/wave.width;
        float arms=__expf(-sq(edge/.62f))+.21f*__expf(-sq((edge+1.16f)/.73f));
        float centre=__expf(-sq((offset+eddy*1.63f)/wave.centre));
        float packet=smoothStep(.24f,.94f,wave.packet+.83f*eddy);
        float swirl=__sinf(wave.k*(t*.76f+eddy)+sq(z)*.57f);
        float narrow=__expf(-sq((offset+.92f*eddy)/(.157f+.033f*fmaxf(t,0))));
        float wash=arms*(packet+.099f)+centre*(.124f+.108f*swirl+.14f*eddy)*(1-u)+.41f*narrow;
        if(wave.returning>0) {
            float arc=__cosf((galley?5.91f:8.41f)*(wave.roll+.21f*eddy));
            float rim=wave.returning*smoothStep(.21f,.998f,arc);
            foam=fmaxf(foam,saturate(rim*bubbles*(galley?1.16f:.528f)));
            slope+=(forward+side*wave.turn)*(.26f*rim*resolved*__sinf(18.74f*wave.roll));
        }
        // Air entrainment falls off rapidly at the slower speeds. Waves
        // and agitated specular reflections persist beyond the white water.
        float aeration=galley?.46f:.147f+1.26f*sq(way);
        float trail=galley?.43f:.28f+.62f*sq(way);
        float energy=wave.energy*(galley?.72f:.285f+.71f*way);
        foam=fmaxf(foam,saturate(wave.energy*aeration*smoothStep(trail,.003f,u)*wash*bubbles*1.54f));
        float rip=__sinf(q*15+2.3f*eddy);
        float turbulent=__expf(-sq(edge*.56f));
        slope+=((side+forward*wave.dr)*(.181f*rip*turbulent)
              +forward*(.146f*centre*swirl)+grain.grad*(.286f*(turbulent+.41f*centre)))*energy*resolved;
    }
}

// Probe the actual shelf beneath the interface. The shoaling wave and
// opposing return train follow ledges, rubble and the exposed island rims.
DEV void swash(const World& world,const Surface& h,float dt,float pixel,float crest,
               float exposure,V3& slope,float& foam) {
    Ray probe{h.p-V3(0,h.epsilon,0),V3(0,-1,0)};
    Hit bed=trace(world,probe,dt,1.45f,UNDER_SEA);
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
    surge=mix(surge,smoothStep(-.106f,.132f,p.y),.39f);
    V3 out=s.normal-h.ng*dot(h.ng,s.normal);
    float rebound=sinf(13.f*bed.t-5.74f*time+2.47f*a.value);
    slope+=(out*(.155f*rebound)+a.grad*.135f+b.grad*.102f)*shallows;
    float rim=bed.t+.52f*(a.value-.5f)+.33f*(b.value-.5f);
    float wash=smoothStep(.27f+.57f*surge,-.028f,rim);
    float edge=__expf(-sq((rim-.26f-.32f*surge)/.076f));
    float bubbles=field(turbulent,76.f,pixel).value;
    float lather=(.076f+froth(p,time,pixel))*smoothStep(.04f,.54f,field(turbulent,.61f,pixel).value);
    lather*=.41f+1.29f*bubbles;
    foam=fmaxf(foam,saturate((wash*(.44f+.91f*surge)+.72f*edge)*lather*shallows));
}

DEV Waves waves(const World& world,const Surface& h,V3 v,float pixel,float dt) {
    float time=world.time+dt;
    V3 p=h.p;
    // The two moles interrupt long-period swell. Small capillary waves
    // continue to form on the protected side of the arms.
    float shelter=lee(p);
    float exposure=1-.621f*shelter;
    V3 wind(-.47f,0,-.88f);
    V3 q=p-wind*time;
    Noise gust=field(q,.047f,pixel);
    V3 drift=V3(gust.value-.5f,0,field(q,.075f,pixel).value-.5f);
    float offshore=field(q*V3(1,1,2.1f),.009f,pixel).value-.5f;
    float strength=clamp(1+.71f*drift.x+.53f*drift.z+.52f*offshore,.52f,1.54f);
    V3 swirl=V3(field(q,.42f,pixel).value-.5f,0,field(q,.57f,pixel).value-.5f);
    // Pairs of moving, uncorrelated wave packets share the same wind
    // but drift in and out of phase. Their crests bend independently.
    V3 crossing=p-V3(.64f,0,-.23f)*time;
    V3 bend=V3(field(crossing,.143f,pixel).value-.5f,0,field(crossing,.209f,pixel).value-.5f);
    V3 surge=V3(field(crossing,1.15f,pixel).value-.5f,0,field(crossing,1.76f,pixel).value-.5f);
    V3 slope;
    float crest=0,variance=0;
    // Stratified logarithmic wavelengths, with a broad crossed train
    // and a narrower fetch from the mouth. Deep-water dispersion, with
    // surface tension at the short end. Integrate the unresolved power
    // into the glossy lobe across the projected footprint of this ray.
    float grazing=rsqrtf(.028f+sq(v.y));
    #pragma unroll 1
    for(int i=12;i<64;++i) {
        float a=-2.04f+(i%3?1.19f:2.87f)*(2*unit(hash32(i+173))-1);
        float k=.215f*exp2f(.158f*(i+unit(hash32(i+343))));
        float peak=smoothStep(.3f,2.1f,k)*smoothStep(84,13,k);
        float amp=(.017f+.029f*peak)*mix(exposure*exposure,exposure,smoothStep(.3f,6.f,k));
        amp*=1-.535f*shelter*smoothStep(7,37,k);
        V3 dir;
        __sincosf(a,&dir.z,&dir.x);
        float delta=k*pixel*sqrtf(1+sq(dot(dir,v)*grazing));
        float resolved=smoothStep(5.28f,1.73f,delta);
        float w=sqrtf(k*(9.81f+.000073f*k*k));
        V3 domain=p+(drift*3.84f+swirl*.68f)*rsqrtf(.67f+k);
        float group=TAU*unit(hash32(i+385));
        float modulation=dot(i%2?bend:drift,dir)*8.53f;
        float energy=1+.41f*__sinf(group+modulation-.13f*time);
        float twist=dot(i%3?swirl:surge,dir)*2.34f;
        float theta=k*dot(dir,domain)-time*w+TAU*unit(hash32(i+819))+
                    (modulation+twist)*smoothStep(.06f,2.f,k);
        amp*=energy*smoothStep(.8f,3.1f,k);
        float s,c; __sincosf(theta,&s,&c);
        slope+=dir*(amp*resolved*c);
        crest+=amp*resolved*s*smoothStep(34,12,k);
        variance+=sq(amp)*(.5f*(1-sq(resolved)));
    }
    // Shorten the windward face of each packet. The occasional steep
    // capillary facet riding over its lip can return a flash of sun.
    float breaking=smoothStep(.138f,.48f,crest*strength);
    slope*=strength*clamp(1+crest*1.79f+1.35f*breaking,.63f,2.97f);
    Noise chop=field(q,1.76f,pixel);
    slope+=chop.grad*(.103f*exposure*exposure);
    float foam=0;
    float cap=smoothStep(.39f,.62f,crest*strength);
    if(cap>0) foam=cap*froth(p,time,pixel)*.68f;
    swash(world,h,dt,pixel,crest,exposure,slope,foam);
    sternWash(world,p,time,pixel,slope,foam);
    float spread=.018f+.134f*exposure*strength;
    V3 n=perturb(h.normal,slope,h.ng);
    // A crest contains steeper, short-lived facets on the back of its
    // lip. Preserve a second slope population for direct solar reflection
    // as even a small fraction of a pixel can resolve a flash.
    float area=exposure*smoothStep(-.01f,.235f,crest*strength);
    V3 lip=n;
    if(area>0) {
        V3 small=field(q+chop.grad*.032f,4.66f,pixel).grad;
        // Short crests driven straight into the mouth curl more steeply
        // than the oblique long waves. Group their highlights along the lip.
        V3 curl=V3(-.132f,0,-.991f)*(.73f+chop.value*.63f)+chop.grad*.27f+small*.22f;
        lip=normalize(n-(curl-h.ng*dot(curl,h.ng)));
    }
    return {n,lip,sqrtf(.00014f+variance*.36f),foam,spread,area};
}

DEV float waterFresnel(float c) {
    c=saturate(c);
    float ct=sqrtf(1-(1-c*c)*.5625f);
    float rs=(c-1.333f*ct)/(c+1.333f*ct);
    float rp=(ct-1.333f*c)/(ct+1.333f*c);
    return .5f*(rs*rs+rp*rp);
}

// Freshwater is built from capped vessels, droplets, two parabolic jets,
// a pool and the waterfall and film in its drain. Keep waves in metres,
// including the two points of impact in the meshes' own coordinates.
DEV V3 freshRipples(const Surface& h,const Affine& inv,float time,float pixel) {
    V3 p=h.local;
    float up=fabsf(h.ng.y);
    V3 q=h.p+V3(.072f,.16f,-.103f)*time;
    V3 slope=field(q,12.1f,pixel).grad*.041f+field(q,32.f,pixel).grad*.018f;
    bool pool=p.z<-2 && fabsf(p.y-.56f)<.016f;
    bool channel=p.x>2.7f && p.y<.116f;
    if((pool || channel) && up>.61f) {
        float t=(sqrtf(.32f*.32f+19.62f*(1.32f-.56f))-.32f)/9.81f;
        V3 centre=pool?V3(1.42f,0,-2.94f+.744f*t):V3(3.209f,0,0);
        V3 radial=V3(p.x,0,p.z)-centre;
        float r=length(radial);
        float phase=67*r-sqrtf(9.81f*67.f)*time+1.14f*field(q,8.1f,pixel).value;
        float push=(.30f*cosf(phase)+.067f*cosf(phase*1.83f))*__expf(-3.4f*r);
        slope+=normal(inv,radial)*(push*smoothStep(.05f,.014f,pixel)*signNZ(h.ng.y));
        slope+=field(q,97,pixel).grad*(.20f*__expf(-19.f*r));
    } else if(p.z<-2 || p.x>2.51f) {
        // Follow the fine striations over the lip and down the stream.
        V3 stream=p;
        if(p.z<-2) {
            float age=(sqrtf(fmaxf(.01f,sq(.32f)+19.62f*(1.32f-p.y)))-.32f)/9.81f;
            stream=V3(p.x,age-time,p.z-.744f*age);
        } else {
            stream.y+=time*1.6f;
            stream.x-=.79f*time;
        }
        slope+=field(stream,44.f,pixel).grad*.15f+field(stream,126.f,pixel).grad*.12f;
    }
    return perturb(h.normal,slope,h.ng);
}

// Sample the dielectric branch using Snell's law and exact unpolarised
// Fresnel. Count overlaps (e.g. beads embedded in a jet) as one volume.
// Disallow a shading normal that would send the ray through the wrong
// side of a thin shell.
DEV V3 freshDirection(const Surface& h,V3 d,bool entering,float choice,int& submerged) {
    if(!entering && !submerged) submerged=1; // camera below the pool surface
    int next=submerged+(entering?1:-1);
    if(submerged && next) {
        submerged=next;
        return d;
    }
    float eta=entering?1.f/1.333f:1.333f;
    V3 n=h.normal;
    #pragma unroll
    for(int trial=0;trial<2;++trial) {
        float c=saturate(-dot(d,n)),ct2=1-sq(eta)*(1-c*c);
        float ct=sqrtf(saturate(ct2));
        V3 mirror=reflectRay(d,n);
        V3 through=d*eta+n*(eta*c-ct);
        if(trial==0 && (dot(mirror,h.ng)<=0 || (ct2>0 && dot(through,h.ng)>=0))) {
            n=h.ng;
            continue;
        }
        if(ct2<=0 || choice<waterFresnel(entering?c:ct)) return mirror;
        submerged=next;
        return normalize(through);
    }
    return d;
}

// Resolve the first glossy image deterministically. Trace the reflected
// surface and close its diffuse tail under hemispherical incident light.
// Later interfaces (including internal reflections) use Fresnel sampling.
DEV V3 freshMirror(const World& world,const Sky& sky,const Surface& h,V3 d,float pixel,
                   Sampler& rng,float dt,float& transmitted) {
    V3 n=h.normal;
    if(dot(reflectRay(d,n),h.ng)<=0 || dot(transmitWater(d,n),h.ng)>=0) n=h.ng;
    V3 bounce=reflectRay(d,n);
    float F=waterFresnel(-dot(n,d));
    transmitted=1-F;
    Ray ray={h.offset(bounce),bounce};
    Hit hit=trace(world,ray,dt);
    if(hit.instance==NONE) return environment(sky,ray,false,rng)*F;
    Surface s=surface(world,ray,hit);
    if(s.mat==WATER || s.mat==SEA) return sky.ambient*(.22f*F);
    Material m=evaluate(s,pixel,false,false);
    V3 lit=directLight(world,sky,s,-bounce,m,rng,dt,0);
    return (lit+sky.ambient*m.color*(.42f+.34f*s.normal.y))*F;
}

// Small clear basins transmit the sun to the actual lining. Trace both
// legs around the bend, retaining occlusion by rims, columns and jars.
DEV V3 poolLight(const World& world,const Sky& sky,const Surface& s,V3 v,Material m,
                 Sampler& rng,float dt) {
    V3 l=sunSample(sky,rng);
    V3 bent=-transmitWater(-l,V3(0,1,0));
    if(dot(bent,s.ng)<=0) return {};
    Ray r{s.offset(bent),bent};
    Hit hit=trace(world,r,dt);
    if(hit.instance==NONE) return {};
    Surface h=surface(world,r,hit);
    if(h.mat!=WATER || !visible(world,h,l,dt,INF,OPAQUE_ONLY)) return {};
    float transmitted=(1-waterFresnel(l.y))*l.y/bent.y;
    return directBsdf(m,s.normal,v,bent)*sky.direct*transmitted*expVec(-V3(.56f,.19f,.11f)*hit.t);
}

// Single scattering from suspended sediment and entrained air. The
// narrow columns feeding the pool and sluice carry pockets of air, while
// the still wells are clear. A short hemispherical visibility probe at
// the scatter point keeps this fill out of crevices and contact shadows.
DEV V3 freshScatter(const World& world,const Sky& sky,Ray ray,float distance,float dt,
                    float pixel,Sampler& rng,V3& throughput,uint32_t boundary) {
    V3 p=ray.o+ray.d*(distance*rng.next());
    V3 local=point(world.instances[boundary].inv,p);
    float x=local.x,z=local.z,y=local.y;
    bool basin=z<-2.f || x>2.5f;
    float air=0;
    if(basin) {
        // Jet travel time below the mouth and the free fall over the sill.
        float age=(sqrtf(fmaxf(.01f,sq(.32f)+19.62f*(1.32f-y)))-.32f)/9.81f;
        V3 q(x,age-world.time-dt,z-.744f*age);
        if(x>2.5f) q=V3(x-.79f*(world.time+dt),y+1.56f*(world.time+dt),z);
        float bubbles=field(q,79.f,pixel).value;
        float cloud=smoothStep(.34f,.76f,field(q,26.f,pixel).value+.67f*(bubbles-.5f));
        if((fabsf(fabsf(x)-1.42f)<.12f && y>.559f) ||
           (x>2.5f && y>.104f && fabsf(z)<.11f))
            air=.54f+11.f*sq(cloud);
        else {
            float r=sqrtf(sq(x-1.42f)+sq(z+2.67f));
            air=9.f*cloud*__expf(-26.f*r-15.f*fabsf(y-.56f));
            if(x>2.5f) air+=8.f*cloud*__expf(-24.f*(sq(x-3.21f)+sq(z)));
        }
    }
    V3 scatter=V3(.076f,.111f,.124f)+V3(air);
    V3 extinction=scatter+V3(.49f,.099f,.045f);
    V3 tr=expVec(-extinction*distance);
    V3 l=cosine(V3(0,1,0),make_float2(rng.next(),rng.next()));
    float skyView=trace(world,{p,l},dt,.52f,OPAQUE_ONLY).instance==NONE?1.f:.24f;
    V3 light=sky.ambient*V3(.73f,.56f,.42f)*skyView;
    V3 source=throughput*(V3(1)-tr)*scatter/extinction;
    throughput*=tr;
    return source*light;
}

// Thin-lens approximation to caustic folds from crossed wave packets.
// A fold is where one eigenvalue of the transmitted ray map passes
// through zero. Let the other determine how much light it collects.
// This gives arcs and cusps with dark gaps between successive groups.
DEV float focusing(V3 crossing,float depth,float pixel,float time) {
    float strength=smoothStep(7.4f,3.2f,depth)*smoothStep(.127f,.029f,pixel);
    if(strength==0) return 1;
    V3 q=crossing+V3(.29f,0,.47f)*time;
    V3 pos=crossing+V3(field(q,1.47f,pixel).value,0,field(q,1.08f,pixel).value)*.28f;
    float xx=0,xz=0,zz=0;
    #pragma unroll
    for(int i=0;i<10;++i) {
        float a=-3.47f+.311f*i+.12f*unit(hash32(i+194));
        float k=3.96f+6.39f*unit(hash32(i+553));
        float x=cosf(a),z=sinf(a);
        float phase=k*(pos.x*x+pos.z*z)-sqrtf(9.81f*k)*time+i*1.77f;
        float curvature=-.093f*k*__sinf(phase);
        xx+=x*x*curvature;
        xz+=x*z*curvature;
        zz+=z*z*curvature;
    }
    float gain=.285f*depth;
    float centre=1+.5f*gain*(xx+zz);
    float separation=.5f*gain*sqrtf(sq(xx-zz)+4*sq(xz));
    float a=fabsf(centre)-separation,b=fabsf(centre)+separation;
    float width=.019f+.0067f*depth+4.8f*pixel;
    float edge=__expf(-sq(a/width));
    float halo=__expf(-sq(a/.37f));
    float caustic=(.57f*edge/width+.31f*halo)/(.64f+.91f*b);
    return 1+strength*smoothStep(.31f,1.68f,depth)*(caustic-.241f);
}

// Trace the submerged bed through the wavy interface. Direct transmission
// along both paths is spectrally attenuated. At depth only the integrated
// blue-green water-column scattering remains.
__device__ __noinline__ V3 underwater(const World& world,const Sky& sky,const Surface& h,
                                      V3 d,float dt,float footprint) {
    constexpr V3 extinction(.262f,.167f,.114f);
    V3 tr=transmitWater(d,h.normal);
    Ray ray={h.offset(tr),tr};
    Hit hit=trace(world,ray,dt,47.f,UNDER_SEA);
    V3 ambient=sky.ambient*V3(.003f,.035f,.085f)+sky.direct*V3(.00005f,.0008f,.0024f);
    if(hit.instance==NONE) return ambient;
    Surface s=surface(world,ray,hit);
    bool rock=s.mat==WET_ROCK || s.mat==CRAG || s.mat==LIMESTONE;
    Material m=evaluate(s,footprint,(rock || s.mat==SAND) && footprint<.042f,false);
    float dep=fmaxf(.01f,h.p.y-s.p.y);
    if(rock) {
        // The emergent salt/algae stain darkens the bedrock shader.
        // Below the splash zone, pale mineral fines settle on its tops.
        float deposit=smoothStep(.19f,.97f,s.normal.y)*smoothStep(.18f,1.63f,dep);
        float fleck=field(s.p,11.7f,footprint).value;
        fleck=smoothStep(.17f,.83f,fleck+.59f*(field(s.p,56.f,footprint).value-.5f));
        V3 fines=V3(.403f,.354f,.255f)*mix(V3(1),s.tint,.44f);
        m.color=mix(m.color,fines,deposit*(.19f+.79f*fleck));
    }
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
    V3 visibleN=normalize(w.normal+(v-h.ng*nv)*(.66f*sq(spread)/(nv+spread)));
    V3 mirror=reflectRay(-v,visibleN);
    float raw=dot(mirror,h.ng);
    float up=.5f*(raw+sqrtf(sq(raw)+sq(spread*1.07f)));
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
        if(w.breaking>0 && dot(w.lip,v)>0) {
            float alpha=.025f+fminf(.067f,.34f*footprint);
            V3 flash=glossy(w.lip,v,l,alpha,V3(.0204f));
            glint=mix(glint,flash,.49f*w.breaking);
        }
        if((maxcomp(glint)>.0004f || w.foam>0) && visible(world,h,l,dt)) {
            rgb+=sky.direct*(limit(glint,2.91f)*(1-w.foam)+V3(w.foam*.24f*l.y));
        }
    }
    return rgb+sky.ambient*(.8f*w.foam);
}

} // namespace polis::gpu
