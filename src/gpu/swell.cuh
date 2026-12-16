#pragma once

#include "common.cuh"

namespace polis::gpu {

// Limit even a coincident shoaling crest and wake to the proxy bounds.
constexpr float SEA_EXCURSION=.57f;

// Local soundings of the headlands and harbour, and each of the two
// detached islands. No survey is needed out in deep water.
// Pack four contiguous 1536 x 768 charts into three launch planes.
constexpr int CHART_W=1536,ROWS=768,CHART_H=ROWS*4/3,CHART_N=CHART_W*CHART_H;
constexpr int PLANE=CHART_W*ROWS;
struct Chart {
    float west,north,dx,dz;
    DEV Chart(int t) : west(t==0?-456.f:(t==1?-1104.f:(t==2?-112.f:-168.f))),
        north(t==0?61.f:(t==1?1490.f:(t==2?2070.f:122.f))),
        dx(t==0?.625f:(t==1?.5f:(t==2?.75f:.21875f))),
        dz(t==3?.21875f:(t==2?.75f:.5f)) {}
};

struct Shelf { float shallow; V3 inward; };
// Quadratic B-spline over the smoothed bed. Its analytic derivatives
// continuously orient the refracted fronts across the sounding grid.
DEV Shelf surveyAt(const World& world,V3 p,int tile) {
    Chart c(tile);
    float u=(p.x-c.west)/c.dx,v=(p.z-c.north)/c.dz;
    int i=__float2int_rn(u),j=__float2int_rn(v);
    if(i<1 || i>=CHART_W-1 || j<1 || j>=ROWS-1) return {};
    const float* q=world.shelf+tile*PLANE+j*CHART_W+i;
    if(*q<.00002f) return {};
    u-=i; v-=j;
    float a=.5f*sq(.5f-u),b=.5f*sq(.5f+u);
    float m=.5f*sq(.5f-v),n=.5f*sq(.5f+v);
    float h[3],dd[3];
    #pragma unroll
    for(int k=0;k<3;++k) {
        const float* row=q+(k-1)*CHART_W;
        float l=row[-1]-row[0],r=row[1]-row[0];
        h[k]=row[0]+l*a+r*b;
        dd[k]=l*(u-.5f)+r*(u+.5f);
    }
    float left=h[0]-h[1],right=h[2]-h[1];
    float sx=dd[0]*m+dd[1]*(1-m-n)+dd[2]*n;
    float sz=(v-.5f)*left+(v+.5f)*right;
    return {h[1]+left*m+right*n,V3(sx/c.dx,0,sz/c.dz)};
}
DEV Shelf shelfAt(const World& world,V3 p) {
    if(!world.shelf || p.z<61 || (p.z>445 && p.z<1490) || p.z>2646) return {};
    return surveyAt(world,p,p.z<445?0:(p.z<2070?1:2));
}
DEV Shelf basinAt(const World& world,V3 p) {
    if(!world.shelf || p.z<122 || p.z>290 || fabsf(p.x)>168) return {};
    return surveyAt(world,p,3);
}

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

    // Increasing phase towards the shoal turns each front towards the
    // local depth contour, slows it and tightens its leading face.
    DEV void refract(V3 p,float time,float kx,float kz,float amplitude,float offset,
                     Shelf bed,float delay,float gain) {
        float phase=kx*p.x+kz*p.z+offset-sqrtf(9.81f*sqrtf(kx*kx+kz*kz))*time;
        float s,c;
        __sincosf(phase+delay*bed.shallow,&s,&c);
        float front=s+.19f*bed.shallow*(s*s-c*c+.93f*s*c);
        float slope=c+.19f*bed.shallow*(4*s*c+.93f*(c*c-s*s));
        float amplify=1+gain*bed.shallow;
        height+=amplitude*amplify*front;
        gradient+=(V3(kx,0,kz)+bed.inward*delay)*(amplitude*amplify*slope);
        gradient+=bed.inward*(amplitude*(gain*front+amplify*.19f*(s*s-c*c+.93f*s*c)));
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

// The trireme carries a low sole at y = max(.042, rise - .4). Cut
// the interface back into the thickness of the planking. Keep 19 mm
// of solid shell outside the cut, even at the pinched ends. Match
// the six strake edges in galleys.cpp bracketing the wave excursion.
DEV bool insideGalley(const Wake& w,V3 p,float time) {
    if(!rowing(w)) return false;
    float x=p.x-w.stern.x-time*w.velocity.x-16.446f;
    float z=fabsf(p.z-w.stern.z);
    if(fabsf(x)>=17.15f || z>=1.633f) return false;
    float u=saturate((fabsf(x)-12)/5.24f);
    float h=p.y-u*u*u*(x<0?1.67f:1.082f);
    if(h<-.425f) return false;
    float b=1-u*u*(1.52f-.556f*u);
    float r=h<-.404f?mix(1.167f,1.346f,(h+.587f)/.183f)
           :h<-.195f?mix(1.346f,1.457f,(h+.404f)/.209f)
           :h< .034f?mix(1.457f,1.517f,(h+.195f)/.229f)
           :h< .254f?mix(1.517f,1.559f,(h-.034f)/.220f)
                    :mix(1.559f,1.633f,(h-.254f)/.352f);
    return z<r*b-.019f;
}

// Shared by pressure displacement and the breaking crest. The longitudinal
// section of a merchant pinches in as its keel rises. Fit the immersed
// beam from Lines::at(), carry the wave beyond the shoulder tangentially
// and round the two sides smoothly across the leading edge of the post.
struct BowWave {
    float q,energy,span,following,outer=0,outerHeight=0;
    V3 normal,outerNormal;
    DEV BowWave(bool galley,V3 forward,V3 side,V3 p,float time,float scale,float speed,
                float x,float z,float bank) {
        float u=(x/scale-9.34f)/9.5f;
        float a=clamp(u,.535f,1.f);
        float k=a*a,l=k*k;
        float hull=1-.44f*k-.56f*l;
        float bilge=1-.068f*k-.59f*l*l;
        float beam=.083f+2.49f*hull*bilge;
        float dr=.2621f*a*((.88f+2.24f*k)*bilge+(.136f+4.72f*k*l)*hull);
        float flare=dr+.125f*smoothStep(.535f,.11f,u);
        float heel=__sinf(time*(TAU*.157f));
        float radius=beam+flare*9.5f*(a-u)-heel*(.023f*bank+.016f);
        float end=x-18.75f*scale;
        if(galley) {
            // Steeper entry between the last frame and the forward shoe.
            // Continue the pressure front tangentially past the turn.
            u=(x-28.446f)/5.24f;
            a=clamp(u,.412f,1.f);
            float breadth=1-a*a*(1.52f-.556f*a);
            flare=.288f*a*(3.04f-1.668f*a);
            radius=1.508f*breadth+5.24f*flare*(a-u);
            scale=1;
            end=x-33.624f;
        }
        float edge=(z-scale*radius)*rsqrtf(1+flare*flare);
        float round=saturate(.5f+.5f*(end-edge)/.238f);
        float gap=mix(edge,end,round)+.238f*round*(1-round);
        normal=mix((side+forward*flare)*rsqrtf(1+flare*flare),forward,round);
        float way=smoothStep(.14f,1.52f,speed);
        float group=__sinf(1.69f*p.x-.84f*p.z-3.15f*time);
        float crossing=__sinf(.76f*p.x+2.93f*p.z+4.1f*time);
        float roll=group*.62f+crossing*.38f;
        float release=smoothStep(.98f,.36f,u);
        q=gap-.169f-.135f*way-release*(.086f+.086f*way)*roll;
        span=.277f+way*.302f+release*.077f;
        energy=smoothStep(-.35f,.57f,u)*(.74f+.26f*roll)*(galley?.61f:1);
        // Crests running with the wind pile up on the shoulder. A narrow
        // galley also has a steep cutwater. Separate the wave which leaves
        // the planking from the lip which stays against it.
        following=galley?1:smoothStep(.85f,.975f,dot(forward,V3(-.47f,0,-.88f)));
        if(following>0) {
            float back=fmaxf(-end,0),jet=smoothStep(0,3.57f,back);
            float turn=.29f*__sinf(.84f*back+1.58f*time+1.38f*bank)+.19f*roll;
            q-=following*(.08f*jet*(.38f+turn)-.057f*(1-jet));
            span*=1+.47f*following;
            float chamber=galley?1.11f:.91f;
            energy=mix(energy,smoothStep(-.35f,.38f,u)*chamber*(1+.163f*roll),following);
            float radius=.454f+.116f*way+jet*(.168f+.13f*way+turn*.27f);
            float yaw=.258f+.064f*way+.074f*turn;
            outer=gap-radius-yaw*back*(galley?.73f:.45f);
            outerNormal=normal+forward*(yaw*(galley?.73f:.45f));
            outerHeight=following*(.026f+.059f*way)*smoothStep(-.34f,.31f,u)*
                        smoothStep(.006f,.96f,back)*(.87f+turn);
        }
    }
};

// Follow each steering oar through the moving water intersection.
// x is measured from the stern, z from the centreline. Start the pair
// of separated shear layers at the blade and let alternating rolls grow
// downstream. Their phase follows the passing water on that side.
struct SteeringWash {
    float aft,across,bend,fade,pulse,peel;
    DEV SteeringWash(bool galley,float scale,float speed,float bank,float time,V3 p,
                     float x,float z,float level) {
        float heel=galley?0:__sinf(time*(TAU*.157f));
        float y=level-scale*heel*(.046f-.043f*bank);
        aft=(galley?.657f+.520f*y:-.387f*scale+.74f*y)-x;
        float centre=galley?2.219f-.216f*y:2.038f*scale-.153f*y-.025f*bank*heel*scale;
        float advance=fmaxf(0,aft);
        float way=smoothStep(.13f,1.3f,speed);
        float seed=bank*1.39f+.63f*p.x-.51f*p.z;
        float spin=4.41f*advance-5.48f*time*speed+seed;
        float s,c; __sincosf(spin,&s,&c);
        float drag=smoothStep(0,1.6f,advance);
        pulse=s;
        across=z-centre-(.072f+.043f*way)*advance-.117f*drag*s;
        bend=.072f+.043f*way+.516f*drag*c;
        fade=smoothStep(-.52f,-.24f,aft)*smoothStep(2.01f+3.72f*way,.08f,advance);
        // Quarter blade in the lee of the hull rolls water outwards.
        // Carry the departing crest away from the narrower blade groove.
        float lee=galley?(bank<0?1.f:0.f):smoothStep(.56f,.2f,speed);
        peel=lee*smoothStep(-.18f,.33f,aft)*fade;
    }
};

// A broad hollow between the quarters and curved, oblique pressure
// crests. Packet speed, angle and amplitude depend on the actual draft
// family and speed. Encounter with the two cross seas staggers the arms.
struct SternWave {
    float edge,dr,width,energy,packet,centre,k,roll,returning,turn;
    DEV SternWave(Wake w,bool galley,float speed,V3 p,float time,float x,float z,float bank) {
        float aft=fmaxf(-x,0),way=smoothStep(.16f,1.58f,speed);
        float d=aft/w.length;
        float arm=galley?.202f:.147f+.195f*way;
        float a=.89f*p.x+.52f*p.z+2.43f*time+.81f*bank;
        float b=.41f*p.x-1.73f*p.z-3.17f*time;
        float sweep=.61f*__sinf(a)+.39f*__sinf(b);
        float train=1.58f*aft-1.38f*speed*time+1.76f*sweep+bank;
        float s,c; __sincosf(train,&s,&c);
        packet=.59f+.27f*s+.14f*sweep;
        float f=saturate((1.65f-x)/(galley?3.35f:4.75f));
        float ease=f*f*(3-2*f);
        float shoulder=w.width*(galley?.217f:.354f);
        float arc=.32f+arm*aft+shoulder*ease;
        float vary=(.129f+.315f*d)*ease;
        edge=z-arc-vary*(s+.6f*sweep);
        dr=shoulder*6*f*(1-f)/(galley?3.35f:4.75f)+(x<0?arm:0)+1.58f*vary*c;
        width=(galley?.442f:.395f+.308f*way)+.029f*aft;
        energy=smoothStep(1.65f,.28f,x)*smoothStep(1,.025f,d);
        centre=.137f*w.width+.101f*aft;
        k=9.81f/fmaxf(.93f,speed*speed);
        float slow=smoothStep(.56f,.2f,speed);
        float curl=.083f*__sinf(2.44f*bank*z+1.97f*time);
        float radial=galley?.338f:.447f;
        turn=2*radial*z;
        roll=x+(galley?.859f:.518f)+radial*z*z+curl+.083f*__sinf(3.7f*time+1.34f*x);
        float breadth=(galley?.81f:.585f)+.152f*aft;
        returning=(galley?1:slow)*energy*__expf(-sq(z/breadth));
    }
};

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
    DEV float curl(int i,int k,float bank) const {
        return 2*unit(hash32(uint32_t(i+31+68*k+(bank<0?257:0))))-1;
    }
    DEV float load(float curl,float time,int k) const {
        // Different incidence in each tier, modulated by the sea passing
        // the blade. No changes to the actual pin or stroke angle.
        return (.73f+.145f*k)*(.91f+.332f*curl+.234f*__sinf(4.67f*curl-2.49f*time));
    }

    // Lowest edge of the 775 mm blade, including feather about the loom.
    // In the frame of the thole, mirrored into each bank by the caller.
    DEV V3 edge(float seconds,float inset) const {
        float s,c; __sincosf(seconds*(TAU/2.4f),&s,&c);
        float x=-.828f*s,y=-h-plunge(c);
        V3 axis=V3(x,y,sqrtf(sq(L)-x*x-y*y))/L;
        V3 face=normalize(cross(V3(0,1,0),axis));
        float sw,cw;
        __sincosf(.82f*smoothStep(0,1,(.05f-c)*1.34f),&sw,&cw);
        float width=.094f*mix(.712f,.996f,smoothStep(0,.124f,inset));
        return axis*(L-inset)+(face*sw+cross(face,axis)*cw)*width;
    }
};

// Solve in a frame translated to the point of closest approach. Float
// subtraction at the original camera range can lose an entire millimetre
// drop. Transform the long axis into a sphere and keep both interfaces.
DEV void fallingBead(V3 p,V3 d,V3 axis,float half,float radius,float bank,
                     float& stop,float& dx,float& dz) {
    float centre=dot(-p,d);
    if(centre< -half || centre>stop+half) return;
    p+=d*centre;
    if(length2(p)>sq(half)) return;
    float stretch=radius/half-1;
    V3 q=p+axis*(stretch*dot(axis,p));
    V3 v=d+axis*(stretch*dot(axis,d));
    float a=length2(v),b=dot(q,v);
    float det=b*b+a*(sq(radius)-length2(q));
    if(det<=0) return;
    float f=sqrtf(det);
    float t=(-b-f)/a;
    if(centre+t<.000024f) t=(-b+f)/a;
    if(centre+t<.000024f || centre+t>=stop) return;
    V3 n=q+v*t;
    n=normalize(n+axis*(stretch*dot(axis,n)));
    bool entering=dot(n,d)<0;
    n.z*=bank;
    uint32_t oct=packNormal(entering?n:-n);
    // Reserve the small values of u for the two ordinary wave slopes.
    dx=(entering?1.f:-1.f)*(16.f+float(oct&65535u));
    dz=float(oct>>16);
    stop=centre+t;
}

// Water on the cutting edge coalesces into small threads. Each thread
// stretches as successive parcels fall away. After separation the launch
// velocity includes the actual velocity of this point of the turning oar.
// The uniform translation of the hull cancels in this moving frame.
__device__ __noinline__ void drainBlade(const OarRow& row,V3 origin,V3 d,float bank,
                                      int k,int i,float time,float& stop,float& dx,float& dz) {
    float clock=time+row.angle(0,i,k,bank)*(2.4f/TAU);
    uint32_t seed=hash32(uint32_t(i+16+37*k+(bank>0?113:0))+
                         uint32_t(__float2int_rd(clock/2.4f))*23491u);
    float cycle=2.4f*phase(clock/2.4f);
    origin-=V3(row.stagger+.858f*i,row.h,row.reach);
    #pragma unroll 1
    for(int j=0;j<3;++j) {
        uint32_t id=hash32(seed+773u*j);
        float inset=.032f+.109f*j+.079f*unit(id);
        float first=.598f+.212f*unit(hash32(id+53))-.043f*j;
        float step=.026f+.021f*unit(hash32(id+47));
        int count=4+int(hash32(id+17)%6);
        float volume=(.0053f+.0053f*unit(hash32(id+16)))*(1-.176f*j);
        if(cycle<first || cycle>first+step*count+.34f) continue;
        #pragma unroll 1
        for(int m=0;m<count;++m) {
            float launch=first+step*m;
            float age=cycle-launch;
            if(age<0 || age>.34f) continue;
            uint32_t part=hash32(id+121u*m);
            float drain=.17f+.20f*unit(part);
            V3 source=row.edge(launch,inset);
            V3 speed=(row.edge(launch+.002f,inset)-source)*500.f;
            speed+=V3(.105f*(unit(hash32(part+1))-.5f),-drain,.146f*(unit(hash32(part+5))-.5f));
            V3 pos=source+speed*age-V3(0,4.905f*age*age,0);
            if(pos.y+row.h<-.22f) continue;
            float radius=volume*(.52f+.72f*unit(hash32(part+7)))*smoothStep(0,.009f,age);
            if(radius<.00063f) continue;
            // Elongate the newly released neck, then let it pinch off.
            float tail=step*(drain+9.81f*age)*smoothStep(.19f,.046f,age);
            float half=radius+.59f*tail;
            V3 axis=normalize(V3(-.23f*speed.x,-1,-.12f*speed.z));
            fallingBead(origin-pos,d,axis,half,radius,bank,stop,dx,dz);
        }
    }
}

// Reject banks, tiers and strokes before reconstructing a draining edge.
// A long low ray can pass under many blades. Traverse all affected stations
// inside the narrow wet corridor of each tier, closest hit wins.
__device__ __noinline__ void releaseWater(const Wake& w,V3 o,V3 d,V3 inv,float time,
                                         float& stop,float& dx,float& dz) {
    V3 local=o-w.stern-w.velocity*time-V3(16.446f,0,0);
    float shift=.828f*__sinf(time*(TAU/2.4f));
    #pragma unroll 1
    for(int bank=-1;bank<=1;bank+=2) {
        V3 p(local.x,local.y,bank*local.z),dir(d.x,d.y,bank*d.z),r(inv.x,inv.y,bank*inv.z);
        V3 a=(V3(-14.9f,-.26f,3.62f)-p)*r,b=(V3(14.9f,.49f,5.88f)-p)*r;
        float near=fmaxf(0,maxcomp(minv(a,b))),far=fminf(stop,mincomp(maxv(a,b)));
        if(near>far) continue;
        #pragma unroll 1
        for(int k=0;k<3;++k) {
            OarRow row(k);
            float span=row.reach+sqrtf(sq(row.L)-sq(row.h)-.34f);
            float a0=(span-.63f-p.z)*r.z,b0=(span+.44f-p.z)*r.z;
            float begin=fmaxf(near,fminf(a0,b0)),end=fminf(fminf(stop,far),fmaxf(a0,b0));
            if(end<begin) continue;
            float offset=p.x+shift-row.stagger;
            float x0=offset+begin*dir.x,x1=offset+end*dir.x;
            int first=max(-row.limit,__float2int_ru((fminf(x0,x1)-.55f)/.858f));
            int last=min(row.limit,__float2int_rd((fmaxf(x0,x1)+.55f)/.858f));
            #pragma unroll 1
            for(int i=first;i<=last;++i)
                drainBlade(row,p,dir,bank,k,i,time,stop,dx,dz);
        }
    }
}

// An impulse in the water stays behind as the pin moves away. The
// drive and lift leave stronger rolls than the entry. The hull's speed
// is 1.2 m/s. Slip and weak outward drift spread the ring train.
struct OarTrail {
    float x,z,age,life;
    DEV OarTrail(const OarRow& row,float a,float u,float reach,int j,float curl) {
        float origin=j==1?1.41f:(j==0?.22f:-1.27f);
        age=2.4f*phase((a-origin)/TAU);
        float s,c; __sincosf(origin,&s,&c);
        float dx=-.828f*s,dy=row.h+row.plunge(c);
        float dz=sqrtf(sq(row.L)-sq(dx)-sq(dy));
        float t=1-(1-row.h/dy)*(j==0?.54f:.24f);
        x=u-dx*t+(1.33f+.078f*curl)*age;
        z=reach-row.reach-dz*t-age*(.094f+.124f*curl);
        life=smoothStep(0,.107f,age)*smoothStep(j==1?2.28f:1.41f,j==1?.294f:.047f,age);
    }
    DEV float rim(float curl) const { return .064f+(.363f+.052f*curl)*age; }
};

// Catch the wet blade along its sloping edge. The little hydraulic
// jump lies just aft of the buried face. During recovery keep the last
// release wave moving through the water under the feathered blades.
DEV void bladePush(Swell& sea,V3 along,V3 side,float x,float z,float d,float time) {
    if(x< -18.6f || x>14.48f || z<2.23f || z>7.14f) return;
    float base=time*(TAU/2.4f);
    float sa,ca; __sincosf(base,&sa,&ca);
    float surface=sea.height;
    #pragma unroll 1
    for(int k=0;k<3;++k) {
        OarRow row(k);
        float age=2.4f*phase((base-1.41f)/TAU);
        int mid=__float2int_rn((x-row.stagger+.81f+1.33f*age)/.858f);
        #pragma unroll 1
        for(int previous=mid-1;previous<=mid+1;++previous) {
            if(previous< -row.limit || previous>row.limit || age>2.32f) continue;
            float a=row.angle(base,previous,k,d);
            float curl=row.curl(previous,k,d);
            OarTrail trail(row,a,x-row.stagger-.858f*previous,z,1,curl);
            float scale=.84f+.115f*curl;
            float q=sqrtf(sq(trail.x)+sq(trail.z*scale)+.0001f);
            float ax=trail.x,az=trail.z*sq(scale);
            float gap=q-trail.rim(curl);
            if(fabsf(gap)>.57f) continue;
            float roll=.93f+.235f*(curl*ax-.44f*az)/q;
            float fade=row.load(curl,time-trail.age,k)*trail.life*roll;
            pressure(sea,gap,(along*ax+side*az)/q,16-.85f*age,.204f+.03f*age,.043f*fade);
        }
        if(ca<-.55f) continue;
        float t0=saturate((row.h-surface)/(row.h+row.plunge(ca)));
        int i=__float2int_rn((x-row.stagger+.828f*sa*t0)/.858f);
        if(i < -row.limit || i>row.limit) continue;
        float s,c; __sincosf(row.angle(base,i,k,d),&s,&c);
        float plunge=row.plunge(c);
        float wet=smoothStep(0,.066f,surface+plunge);
        if(wet==0) continue;
        float dy=row.h+plunge,dx=-.828f*s,dz=sqrtf(sq(row.L)-sq(dx)-sq(dy));
        float t=(row.h-surface)/dy;
        float ax=x-row.stagger-.858f*i-dx*t;
        float az=z-row.reach-dz*t;
        float toe=clamp((ax*dx+az*dz)/(sq(dx)+sq(dz)),0,.72f*(1-t));
        float curl=row.curl(i,k,d),force=row.load(curl,time,k);
        ax+=.073f+.013f*curl-toe*dx; az-=toe*dz;
        float r=sqrtf(sq(ax)+sq(az)+.0001f);
        pressure(sea,r,(along*ax+side*az)/r,14+curl,.178f+.051f*force,.063f*wet*force);
    }
}

// The rounded bow ripple ahead of the post needs four metres for the
// pressure envelope to decay below the ray solver's height tolerance.
constexpr float GALLEY_REACH=37.62f;
__device__ __noinline__ void displaceWake(Swell& sea,Wake w,V3 p,float time) {
    V3 d=p-w.stern-time*w.velocity;
    if(fmaxf(fabsf(d.x),fabsf(d.z))>fmaxf(GALLEY_REACH,1.24f*w.length)) return;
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
    float scale=w.width/5.76f;
    float way=smoothStep(.16f,1.52f,speed);
    if(galley?x>26.59f:(x>5.97f*scale && x<21*scale)) {
        BowWave bow(galley,along,side,p,time,scale,speed,x,z,bank);
        float lift=.053f+.107f*way+(.028f-.004f*way)*bow.following;
        pressure(sea,bow.q,bow.normal,9.8f-5.2f*way,bow.span,lift*bow.energy);
        if(bow.outerHeight>0)
            pressure(sea,bow.outer,bow.outerNormal,9.9f-3.63f*way,.363f+.072f*way,bow.outerHeight);
    }
    if(x>1.65f) return;
    if(x> -6.34f) {
        SteeringWash steer(galley,scale,speed,bank,time,p,x,z,sea.height);
        float f=steer.fade*(.57f+.55f*way);
        V3 across=side+along*steer.bend;
        float r=sqrtf(sq(steer.across)+sq(steer.aft+.244f)+.0001f);
        pressure(sea,r,(across*steer.across-along*(steer.aft+.244f))/r,13,.245f,.047f*f);
        float lip=sqrtf(sq(steer.across)+.001f)-.122f-.073f*steer.aft;
        pressure(sea,lip,across*signNZ(steer.across)+along*.073f,14,.232f,
                 .043f*f*smoothStep(-.22f,.2f,steer.aft)*(.78f+.22f*steer.pulse));
        if(steer.peel>0) {
            float curl=steer.across-.231f-.208f*steer.aft+.034f*steer.pulse;
            pressure(sea,curl,across+along*.208f,10,.348f,
                     steer.peel*(.038f+.033f*way)*(.88f+.22f*steer.pulse));
        }
    }
    SternWave stern(w,galley,speed,p,time,x,z,bank);
    float thrust=stern.energy*(galley?.93f:.38f+.62f*way+.22f*smoothStep(.61f,.21f,speed));
    pressure(sea,stern.edge,side+along*stern.dr,stern.k,stern.width,.091f*stern.packet*thrust);
    float centre=__expf(-sq(z/stern.centre));
    if(stern.returning>0) {
        pressure(sea,stern.roll,along+side*stern.turn,galley?5.91f:8.41f,
                 galley?3.13f:1.41f,stern.returning*(galley?.093f:.067f));
    } else {
        pressure(sea,x+.237f*sq(z),along+side*(.474f*z),stern.k,2.61f+way*3,.055f*thrust*centre);
    }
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
        float reach=rowing(w)?GALLEY_REACH:3.68f*w.width;
        if(length2(closest)<fmaxf(sq(reach),envelope)+1) mask|=1u<<i;
    }
    return mask;
}

DEV Swell swellAt(const World& world,V3 p,float time,uint32_t mask) {
    Swell sea;
    Shelf bed=shelfAt(world,p);
    // Principal long swells, crossed and out of phase. Nearby frequencies
    // separate slowly, so high rollers travel together in unequal sets.
    sea.gravity(p,time,-.083f,-.157f,.071f,1.74f);
    sea.gravity(p,time, .125f,-.196f,.051f,4.19f);
    sea.refract(p,time,-.152f,-.316f,.108f,1.37f,bed,2.63f,.28f);
    sea.refract(p,time, .219f,-.427f,.081f,4.14f,bed,3.87f,.42f);
    sea.gravity(p,time,-.226f,-.381f,.046f,4.81f);
    sea.refract(p,time,-.504f,-.516f,.052f,5.01f,bed,4.28f,.49f);
    sea.gravity(p,time, .892f,-.144f,.038f,2.53f);
    sea.gravity(p,time,-.035f,-1.22f,.037f,.571f);
    sea.gravity(p,time,-1.37f, .734f,.021f,3.99f);
    sea.gravity(p,time,-.707f,-2.02f,.019f,2.98f);
    sea.gravity(p,time, 2.27f,-1.68f,.013f,4.75f);
    sea.gravity(p,time,-3.93f,-1.62f,.009f,1.54f);
    sea.gravity(p,time, .903f,-5.87f,.006f,3.76f);
    // Second harmonic sharpens the peaks without changing mean sea level.
    float open=smoothStep(173,130,fabsf(p.x));
    float leeMouth=smoothStep(294,229,p.z);
    float leeQuay=.61f+.39f*smoothStep(244,181,p.z);
    float exposure=1-.807f*open*leeMouth*leeQuay;
    float sx=easeDerivative(173,130,fabsf(p.x))*signNZ(p.x)*leeMouth*leeQuay;
    float sz=open*(easeDerivative(294,229,p.z)*leeQuay+.39f*leeMouth*easeDerivative(244,181,p.z));
    sea.gradient*=exposure*(1+1.61f*sea.height);
    sea.height+=.805f*(sq(sea.height)-.018f);
    sea.gradient-=V3(sx,0,sz)*(.807f*sea.height);
    sea.height*=exposure;
    // Short wind waves grow even inside the arms. On the rock apron
    // the reflected packet returns seaward through the incoming swell.
    // At the inner waterfront these short waves have only a few
    // metres in which to grow between hulls. Keep the open chop.
    float fetch=smoothStep(.69f,.28f,exposure);
    float factor=1-.89f*fetch;
    Swell shortWave;
    shortWave.gravity(p,time,-1.08f,-3.91f,.0127f,3.46f);
    shortWave.gravity(p,time, 4.71f,-2.71f,.0093f,.77f);
    shortWave.gravity(p,time, .48f,-8.23f,.0062f,5.46f);
    sea.height+=shortWave.height*factor;
    sea.gradient+=shortWave.gradient*factor+
        V3(sx,0,sz)*(.89f*.807f*shortWave.height*easeDerivative(.69f,.28f,exposure));
    if(bed.shallow>.00002f) {
        Swell rebound;
        rebound.refract(p,time, .47f,1.64f,.039f,3.21f,bed,-3.95f,.56f);
        rebound.refract(p,time,-1.04f,2.61f,.018f,.73f,bed,-4.83f,.37f);
        sea.height+=bed.shallow*rebound.height;
        sea.gradient+=rebound.gradient*bed.shallow+bed.inward*rebound.height;
    }
    // Short secondary waves radiating back from the coping, submerged
    // slip and armour. The phase follows the actual submerged structure.
    Shelf bank=basinAt(world,p);
    if(bank.shallow>0) {
        Swell back;
        back.refract(p,time,-1.86f,3.61f,.022f,1.19f,bank,-4.03f,.29f);
        back.refract(p,time,3.23f,5.86f,.012f,5.47f,bank,-2.88f,.38f);
        sea.height+=bank.shallow*back.height;
        sea.gradient+=back.gradient*bank.shallow+bank.inward*back.height;
    }
    // The moored merchant in Fleet::plans keeps its port sweep shipped
    // outboard. Two small reflected trains travel off its edges. Bend
    // the source along the inclined stock as the water rises and falls.
    if(world.wakeCount>=4 && fabsf(p.x-129.87f)<1.1f && fabsf(p.z-174.85f)<.85f) {
        float roll=.0098f*__sinf(1.07f*time);
        float dx=p.x-129.87f+.751f*sea.height;
        float dz=p.z-174.85f-.084f*sea.height-roll;
        float r=sqrtf(sq(dx*.64f)+sq(dz)+.0007f);
        float fade=smoothStep(.607f,.079f,r);
        float phase=49*r-21.94f*time+1.3f*__sinf(2.91f*time+dx*9);
        float s,c;
        __sincosf(phase,&s,&c);
        float pulse=.0047f+.0026f*__sinf(3.74f*time);
        V3 ax=V3(1,0,0)+.751f*sea.gradient;
        V3 az=V3(0,0,1)-.084f*sea.gradient;
        V3 radial=(ax*(.4096f*dx)+az*dz)/r;
        sea.height+=pulse*fade*s;
        sea.gradient+=radial*(pulse*s*easeDerivative(.607f,.079f,r))+
              (radial*49+ax*(11.7f*__cosf(2.91f*time+dx*9)))*(pulse*fade*c);
    }
    while(mask) {
        int i=__ffs(mask)-1;
        mask&=mask-1;
        displaceWake(sea,world.wakes[i],p,time);
    }
    for(int i=32;i<world.wakeCount;++i) displaceWake(sea,world.wakes[i],p,time);
    // Guard the proxy bound even where several pressure trains meet.
    if(fabsf(sea.height)>.5f) {
        float r=(fabsf(sea.height)-.5f)/.07f;
        sea.height=signNZ(sea.height)*(.5f+.07f*r/(1+r));
        sea.gradient/=sq(1+r);
    }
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
    bool bracketed=false,found=false;
    #pragma unroll 1
    for(int i=0;i<84;++i) {
        V3 p=origin+ray.d*t;
        Swell sea=swellAt(world,p,time,mask);
        float y=p.y-sea.height;
        if(i==0) sign=signNZ(y);
        float f=sign*y;
        float closing=sign*(dot(ray.d,sea.gradient)-ray.d.y);
        if(fabsf(f)<.000012f || (bracketed && far-previous<.00004f)) {
            if(p.y>=.026f) {
                // Keep the nearest solid hit untouched inside a hull.
                uint32_t hulls=mask;
                while(hulls) {
                    int j=__ffs(hulls)-1;
                    hulls&=hulls-1;
                    if(insideGalley(world.wakes[j],p,time)) return false;
                }
                for(int j=32;j<world.wakeCount;++j)
                    if(insideGalley(world.wakes[j],p,time)) return false;
            }
            stop=start+t;
            dx=sea.gradient.x; dz=sea.gradient.z;
            found=true;
            break;
        }
        if(f<0) {
            far=t; bracketed=true;
        } else {
            if(t>=limit) break;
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
    if(mask || world.wakeCount>32) {
        float cycle=2.4f*phase(time/2.4f);
        if(cycle>.442f && cycle<1.57f) {
            float length=fminf(end,stop)-start,nearest=length;
            while(mask) {
                int i=__ffs(mask)-1;
                mask&=mask-1;
                Wake w=world.wakes[i];
                if(rowing(w)) releaseWater(w,origin,ray.d,inv,time,nearest,dx,dz);
            }
            for(int j=32;j<world.wakeCount;++j) {
                Wake w=world.wakes[j];
                if(rowing(w)) releaseWater(w,origin,ray.d,inv,time,nearest,dx,dz);
            }
            if(nearest<length) { stop=start+nearest; return true; }
        }
    }
    return found;
}
} // namespace polis::gpu
