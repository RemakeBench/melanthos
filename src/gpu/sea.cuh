#pragma once

#include "lighting.cuh"

namespace polis::gpu {

// The survey sees only static rock, sand and masonry. A moving hull,
// plank or oar cannot leave a persistent mark in the refraction field.
__global__ void soundings(World scene,float* raw) {
    int x=blockIdx.x*blockDim.x+threadIdx.x,row=blockIdx.y*blockDim.y+threadIdx.y+blockIdx.z*CHART_H;
    int k=row/ROWS,y=row%ROWS;
    Chart c(k);
    Ray ray={V3(c.west+x*c.dx,263.f,c.north+y*c.dz),V3(0,-1,0)};
    if(k==3) {
        // Include immersed runners in the footprint of the slip.
        ray.o.y=1.72f;
        Hit hit=trace<true>(scene,ray,0,3.4f,CLOSEST);
        raw[row*CHART_W+x]=smoothStep(1.67f,-.07f,hit.t-ray.o.y);
        return;
    }
    Hit hit=trace<true>(scene,ray,0,270.f,UNDER_SEA);
    float depth=fmaxf(0,hit.t-ray.o.y);
    // Concentrate phase delay where the depth becomes less than a
    // fraction of a wavelength. Cap it at the high water contour.
    raw[row*CHART_W+x]=smoothStep(5.17f,.01f,depth)/(1+.155f*depth*depth);
}

__global__ void filterShelf(const float* raw,float* shelf) {
    int x=blockIdx.x*blockDim.x+threadIdx.x,row=blockIdx.y*blockDim.y+threadIdx.y+blockIdx.z*CHART_H;
    int i=row*CHART_W+x,y=row%ROWS;
    int edge=min(min(x,CHART_W-1-x),min(y,ROWS-1-y));
    float h=0,w=0;
    if(edge>=6) {
        #pragma unroll 1
        for(int j=-6;j<=6;++j) {
            #pragma unroll
            for(int k=-6;k<=6;++k) {
                float d=k*k+j*j;
                float weight=__expf(-d*.093f)+1.73f*__expf(-d*.47f);
                h+=raw[i+j*CHART_W+k]*weight;
                w+=weight;
            }
        }
    }
    shelf[i]=smoothStep(6.f,25.f,float(edge))*h/fmaxf(w,1);
}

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
            if(plunge+p.y>-.042f) {
                float dx=-.828f*s,dy=h+plunge,dz=sqrtf(L*L-dx*dx-dy*dy);
                float t=saturate((h-p.y)/dy);
                float ax=u-dx*t,az=z-reach-dz*t;
                // Pressure lip at the actual intersection of the blade
                // with the swell, trailing back over the buried toe.
                float f=clamp((ax*dx+az*dz)/(dx*dx+dz*dz),0,.79f*(1-t));
                float approach=clamp(2.17f*c*t-1.2f,-1,1);
                ax+=(.119f+.028f*curl)*approach-f*dx;
                az-=f*dz+.051f*s;
                float r=sqrtf(ax*ax+az*az+.0001f);
                float q=r+breakup;
                float front=row.drive(s,c,t,plunge+p.y)*smoothStep(.189f,.023f,q);
                float push=.213f*cosf(33*q-2.64f)*front*smoothStep(.15f,.04f,pixel);
                slope+=(forward*ax+side*az)*(push/r);
                churn+=front*(.62f-.44f*approach*ax/r)*row.load(curl,time,k);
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
                churn+=lift*fade*(.58f*streak+.221f*swirl);
            }
        }
    }
    churn=1.31f*(1-__expf(-1.14f*churn));
    slope+=(clump.grad*.21f+fizz.grad*.36f)*churn;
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
            if(wave.turnOver>0) {
                // Flecks torn away at the upturned edge. The pressure
                // and detached sunlit points follow separate time scales.
                Noise spray=field(drift+grain.grad*.031f+V3(0,.36f*time,0),54.f,pixel);
                float specks=smoothStep(.59f,.78f,spray.value+.42f*eddy);
                float jet=wave.burst*__expf(-sq((q-.027f)/.13f));
                foam=fmaxf(foam,saturate(jet*(.105f+1.23f*specks)));
                slope+=(spray.grad*.29f+grain.grad*.411f)*lip*wave.turnOver*resolved;
                crest*=(galley?.21f+.57f*specks:.58f)+.77f*wave.turnOver;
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
            if(galley && bank<0) {
                float flap=q+.16f+.147f*steer.aft-.093f*steer.surge;
                float boil=steer.aft-.49f+.18f*steer.surge+.037f*steer.breakup;
                wash+=steer.fade*(.82f*__expf(-sq(flap/.175f))*(1-steer.surge)
                             +.95f*__expf(-sq(boil/.217f)-sq(q/.37f)));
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
        if(wave.foamAge>0) {
            float fork=(wave.comb-.76f*eddy)/wave.width;
            float curl=__sinf(1.79f*t+2.89f*eddy-2.34f*time+.43f*z*bank);
            float inner=__expf(-sq(fork*1.65f))*(.51f+.37f*curl);
            float outer=__expf(-sq(edge))*(.32f+.86f*packet);
            float swept=wave.foamAge*(inner+outer);
            // Shred the two pressure strips into overlapping strands.
            // At a distance retain coverage of the broken bubbles.
            float stretch=field(drift-forward*(.81f*dot(drift,forward)),
                                2.41f,pixel).value;
            float raft=smoothStep(.26f,.74f,stretch+.43f*eddy+.112f*curl);
            float pale=bubbles*(.39f+1.21f*raft)+(.014f+.131f*raft)*(1-.51f*resolved);
            foam=fmaxf(foam,saturate(swept*pale*(.29f+.88f*way)));
            slope+=(grain.grad*.36f+side*(.28f*curl))*swept*resolved;
        }
        float rip=__sinf(q*15+2.3f*eddy);
        float turbulent=__expf(-sq(edge*.56f));
        slope+=((side+forward*wave.dr)*(.181f*rip*turbulent)
              +forward*(.146f*centre*swirl)+grain.grad*(.286f*(turbulent+.41f*centre)))*energy*resolved;
    }
}

// Test the live strakes on either side of a water sample near the
// moorings. Rolling hulls and sweeps are outside the static survey.
__device__ __noinline__ void hullLapping(const World& world,V3 p,float dt,float pixel,
                                        V3& slope,float& foam) {
    V3 d(0,0,p.z>170?1.f:-1.f);
    Ray probe{p,d};
    Hit hit=trace(world,probe,dt,1.08f,UNDER_SEA);
    if(hit.instance==NONE) {
        probe.d=-d;
        hit=trace(world,probe,dt,1.08f,UNDER_SEA);
    }
    // The broad blade at the eastern berth can point almost along a
    // sounding. Also test across its feather and take the nearer face.
    if(fabsf(p.x-129.74f)<.84f && fabsf(p.z-174.86f)<.86f) {
        Ray side{p,V3(signNZ(129.87f-p.x),0,0)};
        Hit leaf=trace(world,side,dt,fminf(.66f,hit.t),UNDER_SEA);
        if(leaf.instance!=NONE) { hit=leaf; probe=side; }
    }
    if(hit.instance==NONE) return;
    Surface s=surface(world,probe,hit);
    if(s.mat!=WOOD && s.mat!=DARK_WOOD && s.mat!=WET_ROCK &&
       s.mat!=PIGMENT && s.mat!=RED_PAINT && s.mat!=BLUE_PAINT) return;
    float time=world.time+dt;
    V3 across=normalize(V3(s.ng.x,0,s.ng.z)-probe.d*.036f);
    float reach=hit.t*fabsf(dot(across,probe.d));
    float gain=smoothStep(1.08f,.57f,hit.t)*smoothStep(.71f,.008f,reach);
    gain*=smoothStep(.095f,.027f,pixel);
    V3 q=p+V3(.139f,.121f,-.034f)*time;
    Noise swirl=field(q,3.26f,pixel);
    float curl=__sinf(26.f*reach-9.24f*time+3.51f*swirl.value);
    float ebb=__sinf(1.58f*p.x+3.75f*time+.81f*p.z);
    Noise fizz=field(q+swirl.grad*.087f,22.3f,pixel);
    float meniscus=.49f*__expf(-reach*112);
    float close=smoothStep(.234f,.01f,reach);
    float ripple=__sinf(83*reach-17.3f*time+4.37f*fizz.value);
    // The hull shelters the first band from the short wind chop. Lift
    // the meniscus in that band and keep the narrow return ripple.
    float shadow=gain*(.72f-.28f*ebb)*(1-.72f*close);
    slope*=1-shadow;
    slope+=(across*(.065f*curl+.023f*ebb-meniscus+.171f*ripple*close)+
            (swirl.grad*.097f+fizz.grad*.16f)*(.18f+close))*gain;
    float lap=smoothStep(.107f,0,reach+.063f*(swirl.value-.5f))*smoothStep(.32f,.87f,ebb);
    foam=fmaxf(foam,.22f*gain*lap*smoothStep(.45f,.74f,fizz.value));
}

// Probe the actual shelf beneath the interface. The shoaling wave and
// opposing return train follow ledges, rubble and the exposed island rims.
DEV void swash(const World& world,const Surface& h,float dt,float pixel,float crest,
               float exposure,V3& slope,float& foam) {
    V3 p=h.p;
    if(world.wakeCount && pixel<.095f &&
        ((p.z>149 && p.z<162 && fabsf(p.x)<137) ||
         (p.x>106 && p.x<135 && p.z>170 && p.z<183) ||
         (p.x>31 && p.x<68 && p.z>222 && p.z<240)))
        hullLapping(world,p,dt,pixel,slope,foam);
    Ray probe{h.p-V3(0,h.epsilon,0),V3(0,-1,0)};
    Hit bed=trace(world,probe,dt,2.83f,UNDER_SEA);
    if(bed.instance==NONE) return;
    Surface s=surface(world,probe,bed);
    bool timber=s.mat==WOOD || s.mat==DARK_WOOD;
    if(!timber && s.mat!=WET_ROCK && s.mat!=CRAG && s.mat!=SCRUB && s.mat!=SAND &&
       s.mat!=LIMESTONE && s.mat!=SOIL) return;
    Shelf shelf=shelfAt(world,p);
    Shelf bank=basinAt(world,p);
    float time=world.time+dt;
    // On an advancing face the upward normal tilts ashore. Leave a second,
    // slower population of bubbles caught in the returning rip current.
    V3 wind(-.47f,0,-.88f);
    V3 in=normalize(shelf.inward+.45f*bank.inward+.113f*wind);
    V3 tangent=V3(-in.z,0,in.x);
    float run=dot(h.ng,in);
    float surge=smoothStep(-.119f,.218f,p.y+.57f*run+.15f*crest);
    float turn=.45f*__sinf(.92f*p.x+1.37f*p.z-3.71f*time);
    V3 turbulent=p+V3(.151f,.32f,.156f)*time;
    Noise a=field(turbulent,.947f,pixel),b=field(turbulent,4.87f,pixel);
    float broken=a.value-.5f+.55f*(b.value-.5f);
    float shallows=smoothStep(2.81f,.146f,bed.t)*(.34f+.66f*exposure);
    // The rails cut the flow into separate sheltered channels. A thin
    // film turns back over the edges but seldom entrains air here.
    float slip=smoothStep(23,13,fabsf(p.x+119))*smoothStep(17,8,fabsf(p.z-149));
    shallows*=1-.66f*slip;
    V3 out=s.normal-h.ng*dot(h.ng,s.normal);
    float rebound=__sinf(12.4f*bed.t-5.74f*time+3.17f*broken);
    slope+=((out*.18f-in*.081f)*rebound+a.grad*.127f+b.grad*.14f)*shallows;
    float edge=bed.t+.71f*broken+.29f*turn;
    float breaking=smoothStep(.06f,.275f,run+.37f*p.y+.103f*crest)*shelf.shallow;
    float wash=smoothStep(.41f+1.13f*surge,-.11f,edge);
    float rim=__expf(-sq((edge-.28f-.43f*surge)/.14f));
    V3 tide=p-in*(.41f*surge+.136f*rebound)+tangent*(turn*.311f);
    float lace=froth(tide,time,pixel);
    Noise grain;
    float net=foamThreads(tide+wind*(.12f*time),wind,broken,time,pixel,grain);
    // Wind tears the breaking front. A slower population of bubbles
    // remains against the bed after an uprush. Gaps in the stone bed
    // interrupt both, even under a single continuous incoming wave.
    V3 pool=p+wind*(.096f*time)+b.grad*.089f;
    float cavity=smoothStep(.36f,.66f,field(pool,1.34f,pixel).value+.28f*broken);
    float jets=field(pool,6.75f,pixel).value;
    float fingers=smoothStep(.28f,.70f,jets+.53f*(cavity-.5f)-.21f*broken);
    float returnFlow=smoothStep(.88f,.038f,bed.t)*(1-surge)*cavity;
    float veil=(wash*(.12f+.83f*surge)+.41f*rim)*(.024f+1.46f*net+.52f*lace);
    float spill=breaking*(.025f+.46f*lace+1.21f*net);
    float pockets=returnFlow*(.23f*lace+1.41f*net);
    float amount=(veil+spill)*(.035f+1.59f*fingers)*(.68f+.36f*jets+.16f*turn)+pockets;
    if(exposure>.69f && !timber) {
        // While a crest travels back down the rock, the lee pockets
        // retain ribbons of air from the previous pressure maximum.
        // They drift along the ledge instead of following the new rim.
        V3 slow=p+tangent*(.147f*time+.13f*turn)+in*(.21f*time);
        Noise caught=field(slow,.76f,pixel);
        float streak=field(slow+caught.grad*.09f,5.2f,pixel).value;
        float back=smoothStep(1.92f,.316f,bed.t+.41f*broken)*
                   smoothStep(.69f,.98f,exposure)*(.53f+.47f*smoothStep(.14f,-.081f,run));
        float mottle=smoothStep(.26f,.69f,caught.value+.73f*(streak-.5f));
        amount+=back*mottle*(.048f+.54f*froth(slow,time*.34f,pixel)+.66f*net);
        slope+=grain.grad*(back*mottle*.19f);
    }
    foam=fmaxf(foam,saturate(amount*shallows*(timber?.21f:1.f)*(1-.82f*slip)));
    slope+=grain.grad*((.164f*wash+.144f*breaking+.12f*returnFlow)*shallows);
}

DEV Waves waves(const World& world,const Surface& h,V3 v,float pixel,float dt) {
    float time=world.time+dt;
    V3 p=h.p;
    // The two moles interrupt long-period swell. Small capillary waves
    // continue to form on the protected side of the arms.
    float shelter=lee(p);
    float exposure=1-.498f*shelter;
    V3 wind(-.47f,0,-.88f);
    V3 q=p-wind*time;
    Noise gust=field(q,.047f,pixel);
    V3 drift=V3(gust.value-.5f,0,field(q,.075f,pixel).value-.5f);
    float offshore=field(q*V3(1,1,2.1f),.009f,pixel).value-.5f;
    float strength=clamp(.96f+.91f*drift.x+.69f*drift.z+1.21f*offshore,.41f,1.83f);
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
        float amp=(.018f+.026f*peak)*mix(exposure*exposure,exposure,smoothStep(.3f,6.f,k));
        amp*=1-.623f*shelter*smoothStep(8,43,k);
        V3 dir;
        __sincosf(a,&dir.z,&dir.x);
        float delta=k*pixel*sqrtf(1+sq(dot(dir,v)*grazing));
        float resolved=smoothStep(5.28f,1.73f,delta);
        float w=sqrtf(k*(9.81f+.000073f*k*k));
        V3 domain=p+(drift*3.84f+swirl*.68f)*rsqrtf(.67f+k);
        float group=TAU*unit(hash32(i+385));
        float modulation=dot(i%2?bend:drift,dir)*10.83f;
        float energy=.95f+.58f*__sinf(group+modulation-.13f*time);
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
    float cap=smoothStep(.352f,.657f,crest*strength+.36f*p.y);
    if(cap>0) foam=cap*froth(p,time,pixel)*.68f;
    // Patches of calm travel between the gusts. Preserve the incoming
    // gravity waves, damp short capillaries before adding local returns.
    float calm=smoothStep(.31f,.69f,shelter)*smoothStep(.16f,-.24f,
               .58f*swirl.x+.29f*surge.z+drift.z*.68f-.145f);
    slope*=1-.73f*calm;
    swash(world,h,dt,pixel,crest,exposure,slope,foam);
    sternWash(world,p,time,pixel,slope,foam);
    float spread=(.011f+.106f*exposure*strength)*(1-.62f*calm);
    V3 n=perturb(h.normal,slope,h.ng);
    // A crest contains steeper, short-lived facets on the back of its
    // lip. Preserve a second slope population for direct solar reflection
    // as even a small fraction of a pixel can resolve a flash.
    float area=exposure*smoothStep(-.048f,.21f,crest*strength+.38f*p.y);
    area*=.42f+.58f*smoothStep(.72f,1.14f,strength);
    V3 lip=n;
    if(area>0) {
        V3 small=field(q+chop.grad*.032f,4.66f,pixel).grad;
        // Steep faces form both at the windward lip and where a short
        // return wave folds into the wind. Keep a coherent heading across
        // a packet, with finer variation from the local capillary slope.
        float opposing=smoothStep(.32f,.56f,swirl.x+.33f*drift.z+.436f);
        float turn=dot(swirl,wind)*2.18f;
        V3 curl=mix(V3(-.24f-.32f*turn,0,-.91f+.25f*turn),
                    V3(-.082f-.31f*turn,0,.89f+.22f*turn),opposing);
        curl*=.66f+chop.value*.87f;
        curl+=chop.grad*.27f+small*.23f;
        // Small faces on the sides of crossed crests return the low
        // sun. Keep the turn coherent over the width of a single lip.
        float wing=smoothStep(.49f,.8f,bend.x+.59f+.24f*surge.z);
        V3 side=mix(V3(.68f+.42f*swirl.z,0,.22f+.33f*turn),
                    V3(-.42f+.47f*drift.z,0,.69f+.17f*turn),opposing);
        curl=mix(curl,side+small*.32f,wing);
        lip=normalize(n-(curl-h.ng*dot(curl,h.ng)));
    }
    float alpha=sqrtf(.000042f+variance*(.153f-.065f*shelter));
    return {n,lip,alpha*(1-.73f*calm),foam,spread,area};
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
    float strength=smoothStep(7.7f,3.56f,depth)*smoothStep(.105f,.016f,pixel);
    if(strength==0) return 1;
    V3 q=crossing+V3(.29f,0,.47f)*time;
    V3 pos=crossing+V3(field(q,1.47f,pixel).value,0,field(q,1.08f,pixel).value)*.155f;
    float xx=0,xz=0,zz=0;
    #pragma unroll
    for(int i=0;i<10;++i) {
        float a=-3.47f+.311f*i+.12f*unit(hash32(i+194));
        float k=4.12f+8.15f*unit(hash32(i+553));
        float x=cosf(a),z=sinf(a);
        float phase=k*(pos.x*x+pos.z*z)-sqrtf(9.81f*k)*time+i*1.77f;
        float curvature=-.078f*k*__sinf(phase);
        xx+=x*x*curvature;
        xz+=x*z*curvature;
        zz+=z*z*curvature;
    }
    float gain=.285f*depth;
    float centre=1+.5f*gain*(xx+zz);
    float separation=.5f*gain*sqrtf(sq(xx-zz)+4*sq(xz));
    float a=fabsf(centre)-separation,b=fabsf(centre)+separation;
    float width=.028f+.0073f*depth+3.08f*pixel;
    float edge=__expf(-sq(a/width));
    float halo=__expf(-sq(a/.37f));
    float caustic=(.453f*edge/width+.214f*halo)/(.52f+.75f*b);
    // Overlapping cusps saturate gradually. Attenuate in the quiet
    // patches between packets and where the optical path gets longer.
    float patch=smoothStep(.33f,.694f,field(q,1.38f,pixel).value+
                 .35f*(field(q,5.36f,pixel).value-.5f));
    float gainAtFold=caustic/(1+.085f*caustic);
    return 1+strength*smoothStep(.17f,.94f,depth)*(.18f+1.53f*patch)*(gainAtFold-.24f);
}

// Trace the submerged bed through the wavy interface. Direct transmission
// along both paths is spectrally attenuated. At depth only the integrated
// blue-green water-column scattering remains.
__device__ __noinline__ V3 underwater(const World& world,const Sky& sky,const Surface& h,
                                      V3 d,float dt,float footprint,V3 l,float2 jitter) {
    constexpr V3 extinction(.281f,.128f,.093f);
    V3 tr=transmitWater(d,h.normal);
    if(dot(tr,h.ng)>=0) tr=transmitWater(d,h.ng);
    Ray ray={h.offset(tr),tr};
    Hit hit=trace(world,ray,dt,47.f,UNDER_SEA);
    V3 ambient=sky.ambient*V3(.001f,.017f,.062f)+sky.direct*V3(.00004f,.00045f,.0021f);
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
        V3 fines=V3(.53f,.449f,.359f)*mix(V3(1),s.tint,.35f);
        m.color=mix(m.color,fines,deposit*(.35f+.53f*fleck));
        m.color*=1+.16f*s.normal.y-.23f*(1-fleck);
    }
    V3 tint=expVec(-extinction*hit.t);
    // Pale sediment from the shoal adds blue-green scattered light.
    // Through deeper water the round trip to sand rapidly disappears.
    float shoal=smoothStep(16.2f,4.f,dep);
    V3 volume=ambient*(V3(1)-expVec(-extinction*(2*hit.t)));
    float direct=sky.preset==8?0:smoothStep(.07f,.56f,l.y);
    float suspended=smoothStep(1.36f,6.57f,dep)*(.13f+.87f*direct);
    float drift=field(s.p+V3(.21f,0,-.051f)*(world.time+dt),.043f,footprint).value;
    volume+=sky.ambient*V3(.007f,.157f,.169f)*(shoal*suspended*(.71f+.59f*drift));
    // Air caught directly under a wet strake softens its submerged
    // silhouette. Follow the actual trace, including the steering blade.
    if(s.mat==WOOD || s.mat==DARK_WOOD || s.mat==PIGMENT || s.mat==BLUE_PAINT || s.mat==RED_PAINT) {
        float frosted=smoothStep(.99f,.41f,dep)*smoothStep(.001f,.127f,hit.t);
        V3 q=s.p+V3(.18f,.36f,.05f)*(world.time+dt);
        float suspendedAir=frosted*(.43f*field(q,7.3f,footprint).value+
                                     .32f*field(q,43.f,footprint).value+.23f);
        tint*=expVec(-V3(.93f,.49f,.34f)*suspendedAir);
        volume+=sky.ambient*V3(.052f,.151f,.152f)*suspendedAir;
    }
    float occlusion=.33f+.67f*saturate(s.normal.y);
    if(dep<6 && footprint<.078f) {
        V3 above=cosine(s.normal,jitter);
        if(!visible(world,s,above,dt,fminf(.97f,hit.t),OPAQUE_ONLY)) occlusion*=.23f;
    }
    V3 irradiance=sky.ambient*expVec(-extinction*(1.12f*dep))*(.54f*occlusion);
    if(sky.preset==8) return volume+m.color*tint*irradiance;
    V3 sun=-transmitWater(-l,V3(0,1,0));
    float age=world.time+dt;
    V3 flat=s.p+sun*(-s.p.y/sun.y);
    // Estimate the sun's crossing with a moving low frequency facet.
    // Correct both the bend under water and the start of the above-
    // water shadow ray, without applying the view ray's surface tilt.
    Swell facet;
    facet.gravity(flat,age,-.152f,-.316f,.108f,1.37f);
    facet.gravity(flat,age,.219f,-.427f,.081f,4.14f);
    facet.gravity(flat,age,-.504f,-.516f,.052f,5.01f);
    facet.gravity(flat,age,.892f,-.144f,.038f,2.53f);
    float swell=1-.79f*lee(flat);
    // The crossing also samples the short capillaries. Integrate their
    // unresolved angular spread into the transmitted penumbra at depth.
    facet.gravity(flat,age,4.714f,-2.13f,.012f,1.16f);
    facet.gravity(flat,age,-2.97f,-7.71f,.007f,3.31f);
    // Evaluate the caustic at the coherent crossing. Sampling the
    // penumbra separately avoids blurring out a resolved lens fold.
    V3 fold=s.p+sun*(fmaxf(.002f,facet.height*swell-s.p.y)/sun.y);
    V3 facetSpread=disk(jitter)*(.043f+.054f*swell);
    V3 n=normalize(V3(facetSpread.x,1,facetSpread.y)-facet.gradient*swell);
    sun=-transmitWater(-l,n);
    float nl=saturate(dot(sun,s.normal));
    float path=fmaxf(.002f,facet.height*swell-s.p.y)/sun.y;
    V3 crossing=s.p+sun*path;
    // The bottom shadow of a hull includes the submerged keel on the
    // bent segment and the rail, rigging and sail on the solar segment.
    if(nl>0 && visible(world,s,sun,dt,path,OPAQUE_ONLY) &&
       trace(world,{crossing+V3(0,h.epsilon,0),l},dt,INF,OPAQUE_ONLY).instance==NONE) {
        float light=focusing(fold,path,footprint,age);
        light*=saturate(dot(n,l))/sun.y*(1-waterFresnel(dot(l,n)));
        // The direct peak is rich in yellow on the pale mineral bed.
        // Its broad surrounding light retains the blue water tint.
        V3 foldLight=V3(light);
        if(rock || s.mat==SAND) foldLight+=V3(.314f,.036f,-.247f)*fmaxf(0,light-1.f);
        irradiance+=expVec(-extinction*path)*sky.direct*foldLight*(nl/PI);
        volume+=sky.direct*V3(.001f,.009f,.008f)*(shoal*nl*direct*smoothStep(.29f,4.17f,dep));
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
    V3 visibleN=normalize(w.normal+(v-h.ng*nv)*(.36f*sq(spread)/(nv+spread)));
    V3 mirror=reflectRay(-v,visibleN);
    float raw=dot(mirror,h.ng);
    float up=.5f*(raw+sqrtf(sq(raw)+sq(spread*.82f)));
    mirror=normalize(mirror+(up-raw)*h.ng);
    h.normal=normalize(mirror+v);
    // Sample the slope variance of capillaries shorter than the projected
    // pixel. Retain the resolved normal for the bed, direct light and the
    // filter guide. The unjittered terms preserve motion of the crests.
    V3 delta=disk(rng.pair(6))*(1.19f*w.alpha);
    V3 glossyN=normalize(h.normal+localToWorld(h.ng,delta));
    V3 scatter=reflectRay(-v,glossyN);
    float elevation=dot(scatter,h.ng);
    reflection=normalize(scatter+h.ng*(sqrtf(sq(elevation)+.000083f)-elevation));
    coefficient=(1-w.foam)*waterFresnel(dot(h.normal,v))*smith(up,sq(spread*.51f));
    // Neighbouring waves interrupt the reflected atmospheric aureole
    // at low solar elevation. Account for the extra sky scatter under
    // the obscuring faces and keep the direct disc separate.
    float grazing=sky.preset==8?0:smoothStep(.59f,.35f,sky.sun.y);
    float obscure=0;
    if(grazing>0) {
        float az=dot(normalize(V3(sky.sun.x,0,sky.sun.z)),normalize(V3(-v.x,0,-v.z)));
        obscure=.62f*grazing*smoothStep(.61f,.022f,v.y)*(1-smoothStep(.86f,.994f,az));
        coefficient*=1-obscure;
    }
    V3 l=sky.preset==8?V3(0,1,0):sunSample(sky,rng);
    Surface water=h;
    // Transmit through the incident facet. Only the mirror direction
    // above needs the grazing-angle visibility correction.
    V3 micro=localToWorld(h.ng,delta)*.7f;
    water.normal=normalize(w.normal+micro);
    if(dot(water.normal,v)<.05f) water.normal=h.normal;
    V3 rgb=underwater(world,sky,water,-v,dt,footprint,l,rng.pair(21))*(1-w.foam-coefficient);
    rgb+=sky.ambient*V3(.117f,.219f,.391f)*(obscure*smoothStep(.54f,.07f,v.y));
    if(sky.preset==8) {
        // Allow the same small transverse facets that scatter the
        // visible sill to scatter the flame above it. The luminous
        // return widens in the gusts between the quieter patches.
        Surface lamp=h;
        lamp.normal=normalize(h.normal+localToWorld(h.ng,delta)*(.61f+11.f*w.spread));
        rgb+=lampLight(world,lamp,v,{},rng,dt,true)*(1-w.foam);
    } else {
        float diskWidth=w.alpha*mix(.84f,1.f,smoothStep(.33f,.61f,l.y));
        V3 glint=dot(w.normal,v)>0?glossy(w.normal,v,l,diskWidth,V3(.0204f)):V3();
        if(w.breaking>0 && dot(w.lip,v)>0) {
            float alpha=.023f+fminf(.067f,.27f*footprint);
            V3 flash=glossy(w.lip,v,l,alpha,V3(.0204f));
            // A rising lip seen against low water occupies more image
            // area than the horizontal patch which carries it.
            float projection=clamp(dot(w.lip,v)/fmaxf(.12f,nv),.35f,3.72f);
            glint=mix(glint,flash*projection,.94f*w.breaking);
        }
        if((maxcomp(glint)>.0004f || w.foam>0) && visible(world,h,l,dt)) {
            glint*=rsqrtf(1+sq(maxcomp(glint)/3.14f));
            rgb+=sky.direct*(glint*(1-w.foam)+V3(w.foam*.24f*l.y));
        }
    }
    return rgb+sky.ambient*(.8f*w.foam);
}

} // namespace polis::gpu
