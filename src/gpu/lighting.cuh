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
    float fraction=mat==FABRIC?.30f*smoothStep(.03f,.38f,luma(c)):.45f;
    return mix(c,V3(sqrtf(c.x),sqrtf(c.y),sqrtf(c.z)),fraction);
}
DEV Material thinLayer(Material m,Mat mat,bool back) {
    m.transmit=sheetFraction(m,mat);
    if(back) m.color=sheetTint(m.color,mat);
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
    return 1+.093f*__sinf(13.2f*time+a)+.067f*__sinf(25.8f*time-2.3f*a)
        +.046f*__sinf(43.6f*time+3*a);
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
    V3 brdf=water?glossy(h.normal,v,l,.052f,V3(.0204f))
                  :directBsdf(thinLayer(m,h.mat,dot(h.normal,l)<0),h.normal,v,l);
    if(!visible(world,h,l,dt,r-.6f*a.radius)) return V3();
    float power=flicker(a.pos,world.time+dt);
    if(day) power*=a.pad*smoothStep(3.5f,2.5f,r);
    else if(water && a.radius>.12f) power*=smoothStep(96,83,r);
    return a.intensity*brdf*(power*total/(choice*(r*r+sq(a.radius))));
}

// An optically thin hot layer. Estimate path thickness from the normal,
// the height of the slice and a rising turbulent field. Thin edges let
// the surroundings show through. The warm core sits above a darker foot.
__device__ __noinline__ Medium burning(const World& world,const Sky& sky,Ray ray,Hit hit,float dt) {
    Surface h=surface(world,ray,hit);
    float time=world.time+dt;
    float y=saturate(h.local.y);
    V3 q=h.local*V3(.91f,3.3f,.91f)+V3(h.p.x*.8f,-5.7f*time,h.p.z);
    float roll=fractal(q,3);
    float rim=saturate(-dot(ray.d,h.normal));
    float thickness=smoothStep(.03f,.92f,rim)*smoothStep(1.1f,.15f,y);
    float fuel=saturate(.85f*thickness+.83f*(roll-.48f)+.11f);
    float tr=__expf(-1.17f*fuel);
    float yellow=smoothStep(.0f,.248f,y)*smoothStep(.96f,.21f,y);
    V3 hot=mix(V3(3.1f,.395f,.012f),V3(14.8f,5.74f,1.17f),fuel*yellow);
    float power=flicker(h.p,time)*(sky.preset==8?.67f:.47f)*(1-tr);
    V3 view=air(sky,ray,hit.t).tr;
    if(world.plumeCount) view*=smoke(world,sky,ray,hit.t).tr;
    return {V3(tr),view*hot*power};
}

DEV V3 directLight(const World& world,const Sky& sky,const Surface& h,V3 v,Material m,
                   Sampler& rng,float dt,int depth) {
    if(h.mat==EMITTER && world.lightMode) {
        if(depth!=0) return V3();
        float glow=flicker(h.p,world.time+dt)*(sky.preset==8?1.f:.46f);
        return V3(9.7f,3.47f,.54f)*h.tint*glow;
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
    if(h.mat==PEEL && m.transmit>0 && dot(h.ng,l)<0) {
        // Backlit wrinkles scatter light preferentially forwards.
        float aim=saturate(-dot(v,l));
        f*=.57f+2.25f*sq(sq(sq(aim)));
    }
    if(world.lightMode && (h.mat==BULB || h.mat==PEEL))
        return f*sky.direct*peelLight(world,h,l,dt)+fire;
    if(maxcomp(f)<1.e-6f || !visible(world,h,l,dt)) return fire;
    return f*sky.direct+fire;
}

} // namespace polis::gpu
