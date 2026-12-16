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
    bool back=choice>1-(1-p)*m.transmit;
    V3 l=cosine(back?-h.normal:h.normal,u);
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
    return (h.mat==SAIL || h.mat==FABRIC || h.mat==LEAF || h.mat==GRASS) && dot(h.ng,l)<0;
}
DEV bool visible(const World& world,const Surface& h,V3 l,float dt,float end=INF,Query q=ANY_SOLID) {
    Ray ray{h.offset(l),l};
    if(q==ANY_SOLID && throughSheet(h,l)) end-=crossSheet(world,h,ray,dt,end);
    return trace(world,ray,dt,end,q).instance==NONE;
}

// Inverse-square area light approximation. Reservoir selection picks a
// single lamp in proportion to a visibility-free power bound. Each selected
// lamp is shadow tested, then divided by its probability of selection.
__device__ __noinline__ V3 lampLight(const World& world,const Surface& h,V3 v,Material m,
                                      Sampler& rng,float dt,bool water) {
    float total=0,choice=0;
    int selected=-1;
    for(int i=0;i<world.lampCount;++i) {
        Lamp a=world.lamps[i];
        V3 delta=a.pos-h.p;
        float q=length2(delta)+sq(a.radius);
        if(q>4096) continue;
        float angle=dot(h.normal,delta)*rsqrtf(q);
        float w=luma(a.intensity)*(.022f+fabsf(angle))/q;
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
    V3 brdf=water?glossy(h.normal,v,l,.045f,V3(.0204f)):directBsdf(m,h.normal,v,l);
    if(!visible(world,h,l,dt,r-.6f*a.radius)) return V3();
    return a.intensity*brdf*(total/(choice*(r*r+sq(a.radius))));
}

DEV V3 directLight(const World& world,const Sky& sky,const Surface& h,V3 v,Material m,
                   Sampler& rng,float dt,int depth) {
    if(sky.preset==8) {
        if(h.mat==EMITTER) return depth==0?V3(15.f,4.08f,.54f)*h.tint:V3();
        if(world.lampCount) return lampLight(world,h,v,m,rng,dt,false);
        return V3();
    }
    V3 l=sunSample(sky,rng);
    if(dot(h.ng,l)<=0 && m.transmit<=0) return V3();
    V3 f=directBsdf(m,h.normal,v,l);
    if(maxcomp(f)<1.e-6f || !visible(world,h,l,dt)) return V3();
    return f*sky.direct;
}

} // namespace polis::gpu
