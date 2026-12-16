#pragma once

#include "swell.cuh"

namespace polis::gpu {

struct Hit {
    float t,u,v;
    uint32_t instance,tri;
};
struct Surface {
    V3 p, local, ng, normal, tint;
    Mat mat;
    float epsilon;
    uint32_t id;
    DEV V3 offset(V3 out) const { return p+ng*copysignf(epsilon,dot(ng,out)); }
};

DEV float reciprocal(float d) {
    return 1.f/copysignf(fmaxf(fabsf(d),1.e-18f),d);
}
DEV V3 reciprocals(V3 d) { return {reciprocal(d.x),reciprocal(d.y),reciprocal(d.z)}; }

DEV float boxNear(const Node& node,V3 o,V3 invD,float stop) {
    V3 a=(node.lo-o)*invD,b=(node.hi-o)*invD;
    float low=fmaxf(maxcomp(minv(a,b)),0.f);
    float high=fminf(mincomp(maxv(a,b)),stop);
    return low<=high*1.0000007f ? low : INF;
}

// One entry per level for the deferred (far) subtree. Skip it outright
// on pop if a closer hit was found. Depth limits shared with the SAH builder.
template<int Depth> struct Traversal {
    struct Entry { uint32_t index; float near; };
    Entry stack[Depth+1];
    int size=0;
    uint32_t current;
    V3 invD;
    DEV Traversal(uint32_t root,V3 d) : current(root),invD(reciprocals(d)) {}
    DEV bool pop(float stop) {
        while(size) {
            Entry e=stack[--size];
            if(e.near<stop) { current=e.index; return true; }
        }
        return false;
    }
    DEV bool leaf(const Node* nodes,V3 o,float stop,uint32_t& first,uint32_t& end) {
        for(;;) {
            first=nodes[current].first;
            uint32_t count=nodes[current].count;
            if(count) { end=first+count; return true; }
            float a=boxNear(nodes[first],o,invD,stop),b=boxNear(nodes[first+1],o,invD,stop);
            if(fminf(a,b)<stop) {
                if(fmaxf(a,b)<stop) stack[size++]={first+(a<=b),fmaxf(a,b)};
                current=first+(a>b);
            } else if(!pop(stop)) return false;
        }
    }
};

DEV bool triangle(const Tri& t,Ray ray,Hit& hit) {
    V3 s=ray.o-t.a, q=cross(ray.d,t.e2);
    float det=dot(q,t.e1);
    if(fabsf(det)<1.e-18f) return false;
    float inv=1/det;
    float u=dot(s,q)*inv;
    if(u<-2.e-6f || u>1.000002f) return false;
    V3 r=cross(s,t.e1);
    float v=dot(ray.d,r)*inv;
    if(v<-2.e-6f || u+v>1.000002f) return false;
    float d=dot(t.e2,r)*inv;
    if(!(d>2.e-5f && d<hit.t)) return false;
    hit.t=d; hit.u=u; hit.v=v;
    return true;
}

enum Query { CLOSEST, ANY_SOLID, OPAQUE_ONLY, BEHIND_FIRE, UNDER_SEA };

// A white emitter triangle is a gas envelope. The dark-tinted emissive
// fissures of a coal are opaque and remain visible through this layer.
DEV bool flameGas(const Tri& t) {return t.mat==EMITTER && t.tint==WHITE;}

// Parameter t is in world metres in both hierarchies. The extra instantiation
// for static soundings leaves camera and shadow traversal unchanged.
template<bool Survey=false>
__device__ __noinline__ Hit trace(const World& world,Ray ray,float dt,float stop=INF,Query query=CLOSEST) {
    Hit result{stop,0,0,NONE,NONE};
    if(!world.tlas) return result;
    Traversal<TLAS_DEPTH> top(0,ray.d);
    uint32_t i,end;
    while(top.leaf(world.tlas,ray.o,result.t,i,end)) {
        for(;i<end;++i) {
            if(i==world.seaInstance) continue;
            const Instance& inst=world.instances[i];
            if constexpr(Survey) if(length2(inst.velocity)>0) continue;
            Ray local{point(inst.inv,ray.o-dt*inst.velocity),vector(inst.inv,ray.d)};
            // Keep the origin near the local mesh. This limits cancellation
            // on centimetre-scale geometry in distant parts of the frame.
            Traversal<BLAS_DEPTH> bot(inst.root,local.d);
            float near=boxNear(world.blas[inst.root],local.o,bot.invD,result.t);
            if(near>=result.t) continue;
            // An emitter override marks the removable flame over a lamp.
            // Per-triangle emitters (live embers, kiln fires) persist all day.
            if(inst.mat==EMITTER && world.lightMode==1) continue;
            float base=fmaxf(near-0.05f,0.f);
            local.o+=local.d*base;
            result.t-=base;
            uint32_t j,last;
            while(bot.leaf(world.blas,local.o,result.t,j,last)) {
                for(;j<last;++j) {
                    const Tri& t=world.tris[j];
                    if constexpr(Survey) {
                        Mat m=inst.mat==INHERIT?t.mat:inst.mat;
                        bool ways=query==CLOSEST && ray.o.x<-90.f && ray.o.z<165.f &&
                                  (m==WOOD || m==DARK_WOOD);
                        if(!ways && m!=SAND && m!=LIMESTONE && m!=SOIL && m!=WET_ROCK &&
                           m!=SCRUB && m!=CRAG) continue;
                    }
                    if(query==BEHIND_FIRE) {
                        if(flameGas(t)) continue;
                    } else if(query==ANY_SOLID || query==OPAQUE_ONLY) {
                        Mat m=inst.mat==INHERIT?t.mat:inst.mat;
                        if(m==EMITTER || (query==OPAQUE_ONLY && (m==SEA||m==WATER))) continue;
                    }
                    if(!triangle(t,local,result)) continue;
                    result.instance=i; result.tri=j;
                    if(query==ANY_SOLID || query==OPAQUE_ONLY) { result.t+=base; return result; }
                }
                if(!bot.pop(result.t)) break;
            }
            result.t+=base;
        }
        if(!top.pop(result.t)) break;
    }
    float endY=ray.o.y+result.t*ray.d.y;
    if(!Survey && world.seaInstance!=NONE && query!=OPAQUE_ONLY && query!=UNDER_SEA &&
       fminf(ray.o.y,endY)<=SEA_EXCURSION && fmaxf(ray.o.y,endY)>=-SEA_EXCURSION &&
       seaCrossing(world,ray,top.invD,dt,result.t,result.u,result.v)) {
        result.instance=world.seaInstance;
        result.tri=world.seaTriangle;
    }
    return result;
}

DEV Surface surface(const World& world,Ray ray,Hit hit) {
    const Instance& inst=world.instances[hit.instance];
    const Tri& tri=world.tris[hit.tri];
    V3 p=ray.o+ray.d*hit.t;
    float eps=6.e-5f+5.e-7f*(maxcomp(absv(ray.o))+hit.t);
    if(hit.instance==world.seaInstance) {
        // A separated drop carries its full octahedral normal instead
        // of the two small wave slopes. Its u sign tracks entry/exit.
        if(fabsf(hit.u)>=16.f) {
            V3 n=unpackNormal(uint32_t(fabsf(hit.u)-16.f)|(uint32_t(hit.v)<<16));
            return {p,p,n,n,V3(1),WATER,fminf(eps,.00012f),inst.id};
        }
        V3 n=normalize({-hit.u,1,-hit.v});
        if(dot(n,ray.d)>0) n=-n;
        return {p,p,n,n,V3(1),SEA,eps,inst.id};
    }
    V3 ng=normal(inst.inv,cross(tri.e1,tri.e2));
    if(dot(ng,ray.d)>0) ng=-ng;
    V3 n=ng;
    if(tri.smooth!=NONE) {
        Smooth s=world.smooth[tri.smooth];
        n=normal(inst.inv,unpackNormal(s.a)*(1-hit.u-hit.v)+unpackNormal(s.b)*hit.u+unpackNormal(s.c)*hit.v);
        if(dot(n,ng)<0) n=-n;
        if(dot(n,ray.d)>=0) n=ng;
    }
    return {p,tri.a+tri.e1*hit.u+tri.e2*hit.v,ng,n,untint(inst.tint)*untint(tri.tint),
            inst.mat==INHERIT?tri.mat:inst.mat,eps,inst.id};
}

} // namespace polis::gpu
