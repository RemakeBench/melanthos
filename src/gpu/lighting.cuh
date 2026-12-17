#pragma once

#include "materials.cuh"
#include "sky.cuh"

namespace polis::gpu {

DEV V3 schlick(V3 f0,float vh) {
    return mix(f0,V3(1),fifth(1-saturate(vh)));
}
DEV V3 specularColor(Material m) {
    return mix(V3(.034f),m.color,m.metal);
}
// A portion of the light goes through a thin coloured layer only once.
// The square root approximates this shorter absorption path compared
// with the normal diffuse return. Keep the albedo bounded, and sample
// the same split for the direct light and indirect transport.
DEV float sheetFraction(Material m,Mat mat) {
    if(mat!=FABRIC) return m.transmit;
    return fminf(.5f,m.transmit*(1+.52f*smoothStep(.18f,.64f,luma(m.color))));
}
DEV V3 sheetTint(V3 color,Mat mat) {
    if(mat!=FABRIC && mat!=LEAF && mat!=GRASS) return color;
    V3 c=clamp(color,0,1);
    if(mat==LEAF) {
        // The silvery outer hairs scatter reflected skylight. Transmission
        // passes through the green tissue under that layer on either face.
        float green=clamp(.68f*c.y+.32f*sqrtf(c.y),.053f,.57f);
        return V3(fminf(.714f*green,.42f*c.x+.195f*sqrtf(c.x)),green,
                  fminf(.23f*green,.41f*c.z+.047f*sqrtf(c.z)));
    }
    float fraction=mat==FABRIC?.30f*smoothStep(.03f,.38f,luma(c)):.45f;
    return mix(c,V3(sqrtf(c.x),sqrtf(c.y),sqrtf(c.z)),fraction);
}
DEV V3 leafReflectance(V3 c) {
    // Preserve the lighter, felted underside but keep its blue return
    // below the green peak. The darker cuticle needs much less correction.
    float felt=smoothStep(.093f,.268f,c.z);
    return mix(c,V3(fminf(c.x,.797f*c.y),c.y*.89f,fminf(c.z,.486f*c.y)),felt);
}
DEV Material thinLayer(Material m,Mat mat,bool back) {
    m.transmit=sheetFraction(m,mat);
    if(back) m.color=sheetTint(m.color,mat);
    else if(mat==LEAF && m.transmit>0) m.color=leafReflectance(m.color);
    return m;
}
DEV float smith(float nv,float a2) {
    return 2*nv/(nv+sqrtf(nv*nv*(1-a2)+a2));
}
// GGX with separable Smith masking. Includes the light cosine.
DEV V3 glossy(V3 n,V3 v,V3 l,float alpha,V3 f0) {
    float nl=dot(n,l);
    if(nl<=0) return V3();
    float nv=fmaxf(dot(n,v),.002f),a2=alpha*alpha;
    V3 h=normalize(v+l);
    float nh=saturate(dot(n,h));
    float D=a2/(PI*sq((1-nh*nh)+a2*nh*nh));
    float G=smith(nv,a2)*smith(nl,a2);
    return schlick(f0,dot(h,v))*(D*G/(4*nv));
}
DEV V3 directBsdf(Material m,V3 n,V3 v,V3 l) {
    float nl=dot(n,l);
    float diffuse=nl>0 ? nl*(1-m.transmit) : -nl*m.transmit;
    return m.color*((.958f/PI)*(1-m.metal)*diffuse)
          +glossy(n,v,l,m.rough*m.rough,specularColor(m));
}

// Sample the distribution of visible GGX normals by stretching the view
// and sampling a projected disk in the isotropic frame.
DEV V3 sampleGloss(V3 n,V3 v,float alpha,float2 u) {
    V3 x=basisX(n),y=cross(n,x);
    V3 w=normalize(V3(alpha*dot(x,v),alpha*dot(y,v),fmaxf(.001f,dot(v,n))));
    V3 t=w.z<.99998f ? normalize(V3(-w.y,w.x,0)) : V3(1,0,0);
    V3 b=cross(w,t),p=disk(u);
    p.y=mix(sqrtf(1-p.x*p.x),p.y,.5f*(1+w.z));
    V3 h=p.x*t+p.y*b+w*sqrtf(saturate(1-p.x*p.x-p.y*p.y));
    return normalize((x*h.x+y*h.y)*alpha+n*fmaxf(h.z,0));
}
DEV V3 scatter(Material m,const Surface& h,V3 v,Sampler& rng,int depth,V3& weight) {
    float p=.077f+.863f*m.metal;
    float2 u=depth==0?rng.pair(4):make_float2(rng.next(),rng.next());
    float choice=rng.next();
    if(choice<p) {
        float alpha=m.rough*m.rough;
        V3 micro=sampleGloss(h.normal,v,alpha,u);
        V3 l=reflectRay(-v,micro);
        float nl=dot(h.normal,l);
        if(nl<=0 || dot(h.ng,l)<=0) weight=V3();
        else weight*=schlick(specularColor(m),dot(micro,v))*(smith(nl,alpha*alpha)/p);
        return l;
    }
    bool back=choice>1-(1-p)*sheetFraction(m,h.mat);
    // A fraction of the sunlight passes straight through the dry film,
    // softened by fine wrinkles. This also lets underlying veins and
    // the edges of other layers show through a lifted membrane.
    bool clear=back && h.mat==PEEL && choice>1-.36f*(1-p)*m.transmit;
    V3 l=clear ? normalize(-v+localToWorld(-v,disk(u))*.051f)
               : cosine(back?-h.normal:h.normal,u);
    if(back) m.color=sheetTint(m.color,h.mat);
    else if(h.mat==LEAF && m.transmit>0) m.color=leafReflectance(m.color);
    weight*=m.color*((.958f*(1-m.metal))/(1-p));
    if((dot(h.ng,l)<0)!=back) weight=V3();
    return l;
}

DEV V3 sunSample(const Sky& sky,Sampler& rng) {
    V3 offset=disk(rng.pair(2))*.00465f;
    return normalize(sky.sun+localToWorld(sky.sun,offset));
}

// The diffuse transmission lobe accounts for one physical layer. Cross
// its exit face once, without ignoring an entire instance or jumping a
// fixed distance through the seams, hems or other sheets behind it.
__device__ __noinline__ float crossSheet(const World& world,const Surface& h,Ray& ray,
                                        float dt,float end) {
    float gauge=h.mat==SAIL?.011f:(h.mat==FABRIC?.016f:.003f);
    if(h.mat==PEEL) gauge=.00058f;
    float maxPath=gauge/fmaxf(.085f,-dot(h.ng,ray.d));
    Hit hit=trace(world,ray,dt,fminf(end,maxPath));
    if(hit.instance==NONE) return 0;
    const Instance& inst=world.instances[hit.instance];
    const Tri& tri=world.tris[hit.tri];
    if(inst.id!=h.id || (inst.mat==INHERIT?tri.mat:inst.mat)!=h.mat) return 0;
    // Inspect the outward winding before surface() would face it to the
    // incident ray. A nearby entry face or a folded edge is an occluder.
    V3 outward=normal(inst.inv,cross(tri.e1,tri.e2));
    if(dot(outward,ray.d)<=0 || dot(outward,h.ng)>-.45f) return 0;
    V3 push=outward*h.epsilon;
    ray.o+=ray.d*hit.t+push;
    return hit.t+dot(push,ray.d);
}
DEV bool throughSheet(const Surface& h,V3 l) {
    return (h.mat==SAIL || h.mat==FABRIC || h.mat==LEAF || h.mat==GRASS ||
            h.mat==PEEL) && dot(h.ng,l)<0;
}
DEV bool visible(const World& world,const Surface& h,V3 l,float dt,float end=INF,Query q=ANY_SOLID) {
    Ray ray{h.offset(l),l};
    if(q==ANY_SOLID && throughSheet(h,l)) end-=crossSheet(world,h,ray,dt,end);
    return trace(world,ray,dt,end,q).instance==NONE;
}

// Measure the light path through the actual lenticular cross section.
// A taper transmits more than the raised rib. One more overlapping blade
// can pass a filtered fraction. Stems, fruit and dense groups stop it.
__device__ __noinline__ V3 leafLight(const World& world,const Surface& h,V3 l,float dt) {
    Ray r{h.offset(l),l};
    float gauge=crossSheet(world,h,r,dt,INF);
    float thickness=fminf(gauge+.00009f,.0032f);
    V3 light=expVec(-V3(1230,815,1520)*thickness)*1.98f;
    Hit hit=trace(world,r,dt);
    if(hit.instance==NONE) return light;
    if(hit.t>.61f) return {};
    Surface next=surface(world,r,hit);
    if(next.mat!=LEAF) return {};
    r.o=next.offset(l);
    float path=crossSheet(world,next,r,dt,INF);
    light*=V3(.115f,.247f,.046f)*__expf(-676*path);
    if(trace(world,r,dt,INF,ANY_SOLID).instance!=NONE) return {};
    return light;
}

// A small forward lobe through dry onion skin preserves a soft amber
// shadow on the bulb. Cross each membrane separately, stopping at the
// first solid or a third fold. Never skip the rest of the bulb mesh.
__device__ __noinline__ V3 peelLight(const World& world,const Surface& h,V3 l,float dt) {
    Ray ray{h.offset(l),l};
    if(throughSheet(h,l)) crossSheet(world,h,ray,dt,INF);
    V3 light(1);
    for(int i=0;i<2;i++) {
        Hit hit=trace(world,ray,dt,.132f);
        if(hit.instance==NONE) break;
        Surface film=surface(world,ray,hit);
        if(film.mat!=PEEL) return {};
        float cosine=fmaxf(.08f,-dot(film.ng,l));
        light*=V3(.328f,.198f,.076f)*film.tint*sqrtf(cosine);
        ray.o=film.offset(l);
        crossSheet(world,film,ray,dt,INF);
    }
    return trace(world,ray,dt,INF,ANY_SOLID).instance==NONE ? light:V3();
}

// Sample the same gusts on the emitter, its surroundings and its reflection.
DEV float flicker(V3 p,float time) {
    float a=p.x*.70f+p.z*1.27f;
    float draft=__sinf(4.31f*time+1.41f*a);
    return 1+.145f*__sinf(13.2f*time+a+.63f*draft)+.09f*__sinf(28.f*time-2.3f*a)
        +.053f*__sinf(42.f*time+3*a)+.082f*draft;
}

// Inverse-square area light approximation. Reservoir selection picks a
// single lamp in proportion to a visibility-free power bound. Each selected
// lamp is shadow tested, then divided by its probability of selection.
__device__ __noinline__ V3 lampLight(const World& world,const Surface& h,V3 v,Material m,
                                      Sampler& rng,float dt,bool water) {
    float total=0,choice=0;
    int selected=-1;
    bool day=world.lightMode==1;
    for(int i=0;i<world.lampCount;++i) {
        Lamp a=world.lamps[i];
        // Perpetual flames come first. Their pad is a daylight intensity
        // ratio. Under the sun the local pool falls away within metres.
        if(day && a.pad==0) break;
        V3 delta=a.pos-h.p;
        float q=length2(delta)+sq(a.radius);
        if(q>(day?12.25f:(water&&a.radius>.12f?9216.f:4096.f))) continue;
        float angle=dot(h.normal,delta)*rsqrtf(q);
        float w=luma(a.intensity)*(.022f+fabsf(angle))/q;
        if(day) w*=a.pad;
        if(water) {
            V3 halfv=normalize(v+delta*rsqrtf(q));
            w*=.0003f+1.e-5f/sq(.0025f+1-sq(dot(halfv,h.normal)));
        }
        total+=w;
        if(rng.next()*total<w) { choice=w; selected=i; }
    }
    if(selected<0) return V3();
    Lamp a=world.lamps[selected];
    V3 delta=a.pos-h.p;
    V3 jitter=disk(make_float2(rng.next(),rng.next()))*a.radius;
    delta+=localToWorld(normalize(delta),jitter);
    float r=length(delta);
    V3 l=delta/fmaxf(r,1.e-5f);
    // The apparent angular size of a lamp diminishes toward the eye
    // along its reflection. The capillary lobe remains at long range.
    bool sea=water && h.mat==SEA;
    float alpha=sea?.035f+.018f*smoothStep(47,3,r):.061f;
    V3 brdf=water?glossy(h.normal,v,l,alpha,V3(.0204f))
                  :directBsdf(thinLayer(m,h.mat,dot(h.normal,l)<0),h.normal,v,l);
    if(sea) {
        // The flame has a narrow moving image. Keep a broader return
        // where wind roughens the sides of a crest, especially at the
        // base of the lamp where its apparent angular size is larger.
        float wind=smoothStep(.009f,.098f,length(h.normal-h.ng));
        float wake=smoothStep(42,4,r);
        brdf=mix(brdf,glossy(h.normal,v,l,.124f+.072f*wind,V3(.0204f)),
                  .16f+.22f*wind+.28f*wake);
    }
    if(!visible(world,h,l,dt,r-.6f*a.radius)) return V3();
    float power=flicker(a.pos,world.time+dt);
    if(day) power*=a.pad*smoothStep(3.5f,2.5f,r);
    else if(water && a.radius>.12f)
        power*=smoothStep(96,83,r)*(sea?.198f+.181f*smoothStep(15,71,r):.197f);
    else if(!water) power*=1.21f;
    // The source has finite extent. Integrate the hot core and fall
    // away more slowly across the spreading flame and the bright sill.
    float cutoff=a.radius*(a.radius<.061f?(day?3.1f:5.47f):day?1.88f:4.46f);
    return a.intensity*brdf*(power*total/(choice*(r*r+sq(cutoff))));
}

// An optically thin hot layer. Estimate path thickness from the normal,
// the height of the slice and a rising turbulent field. Thin edges let
// the surroundings show through. The warm core sits above a darker foot.
__device__ __noinline__ Medium burning(const World& world,const Sky& sky,Ray ray,Hit hit,float dt) {
    Surface h=surface(world,ray,hit);
    float time=world.time+dt;
    float y=saturate(h.local.y);
    V3 q=h.local*V3(1.43f,4.31f,1.43f)+V3(h.p.x*1.3f,-6.1f*time,h.p.z*2.3f);
    Noise fold=noiseGrad(q*.71f);
    float roll=fractal(q+fold.grad*.36f,3);
    float rim=saturate(-dot(ray.d,h.normal));
    float flow=.72f*roll+.28f*fold.value;
    float lift=y+(.48f-flow)*(.29f+.68f*y);
    float edge=smoothStep(.055f,.929f,rim);
    float core=edge*smoothStep(1.03f,.21f,lift)*smoothStep(.0f,.13f,y);
    // The upper edge is a short-lived trail of broken, translucent
    // streamers. Keep some heat on the cool side of each roll.
    float filaments=.146f+.854f*smoothStep(.341f,.615f,flow);
    float fuel=(core+.19f*edge*smoothStep(.99f,.3f,lift))*filaments;
    float tr=__expf(-1.31f*fuel);
    float yellow=saturate(.79f*core+.76f*(flow-.45f));
    V3 hot=mix(V3(2.26f,.312f,.011f),V3(9.9f,4.09f,.497f),yellow*yellow);
    float power=flicker(h.p,time)*(sky.preset==8?.164f:.464f)*(1-tr);
    V3 view=air(sky,ray,hit.t).tr;
    if(world.plumeCount) view*=smoke(world,sky,ray,hit.t).tr;
    return {V3(tr),view*hot*power};
}

// Pin hairline incandescent seams in the grain, and slowly change the
// temperature of the glow below each crust as oxygen reaches the fuel.
__device__ __noinline__ V3 embers(const World& world,const Sky& sky,const Surface& h,float dt) {
    V3 q=h.p*118.f;
    float t=world.time+dt;
    float charred=fractal(q,3);
    float draft=noise(q*.127f+V3(.3f*t,.69f*t,.11f*t));
    float T=saturate(h.tint.x*(.32f+1.3f*charred+.37f*draft));
    float heat=(.027f+.973f*smoothStep(.401f,.77f,charred))*T;
    float glow=(sky.preset==8?.61f:1.83f)*(.73f+.27f*flicker(h.p,t));
    return V3(1.47f,.043f+.242f*T*T,.019f*T*T)*glow*heat;
}

DEV V3 directLight(const World& world,const Sky& sky,const Surface& h,V3 v,Material& m,
                   Sampler& rng,float dt,int depth) {
    if(h.mat==EMITTER && world.lightMode) {
        if(depth!=0) return V3();
        return embers(world,sky,h,dt);
    }
    if(sky.preset==8) {
        if(world.lampCount) return lampLight(world,h,v,m,rng,dt,false);
        return V3();
    }
    V3 fire;
    if(depth==0 && world.lightMode==1 && world.lampCount)
        fire=lampLight(world,h,v,m,rng,dt,false);
    V3 l=sunSample(sky,rng);
    if(dot(h.ng,l)<=0 && m.transmit<=0) return fire;
    V3 f=directBsdf(thinLayer(m,h.mat,dot(h.normal,l)<0),h.normal,v,l);
    // Reserve the two-blade path integral for primary sunlit leaves.
    // Indirect rays use the same pigment and the single-sheet estimate.
    if(!depth && h.mat==LEAF && m.transmit>0 && dot(h.ng,l)<0 && dot(h.normal,l)<0)
        return f*sky.direct*leafLight(world,h,l,dt)+fire;
    if(h.mat==PEEL && m.transmit>0 && dot(h.ng,l)<0) {
        // Backlit wrinkles scatter light preferentially forwards.
        float aim=saturate(-dot(v,l));
        f*=.57f+2.25f*sq(sq(sq(aim)));
    }
    if(world.lightMode && (h.mat==BULB || h.mat==PEEL))
        return f*sky.direct*peelLight(world,h,l,dt)+fire;
    if(maxcomp(f)<1.e-6f) return fire;
    if(visible(world,h,l,dt)) return f*sky.direct+fire;
    // Retain short-range loss of sky fill at shaded contacts when filtering
    // indirect illumination. A cosine sample and a soft range limit
    // look for real nearby blockers. The direct beam stays unmodified.
    if(!depth && h.ng.y>.55f && m.metal==0 && m.transmit<=0 && h.mat!=SEA) {
        V3 q=cosine(h.ng,rng.pair(24));
        float extent=.025f+.21f*rng.pair(25).x;
        if(!visible(world,h,q,dt,extent,OPAQUE_ONLY)) m.color*=.27f;
    }
    return fire;
}

} // namespace polis::gpu
