#pragma once
#include "scene.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

// Mid-shutter CPU ray used by the director's parapet check. Leave the
// direction unnormalised after transforming into the instance, so the
// distance remains comparable across scaled meshes.
namespace polis::plant_test {
struct Ray {
    V3 eye,d;
    float best=1e5f;
    uint32_t id=NONE;
    template<class Filter>
    void cast(const Scene& s,Filter accept) {
        auto visit=[&](const auto& self,unsigned root,V3 p,V3 v,uint32_t inst)->void {
            const auto& n=(inst==NONE?s.tlas:s.blas)[root];
            auto lo=(n.lo-p)/v,hi=(n.hi-p)/v;
            if(std::max(0.f,maxcomp(minv(lo,hi)))>std::min(best,-maxcomp(-maxv(lo,hi)))) return;
            if(!n.count) {
                self(self,n.first,p,v,inst);
                self(self,n.first+1,p,v,inst);
                return;
            }
            for(unsigned k=n.first;k<n.first+n.count;k++) {
                if(inst==NONE) {
                    const auto& i=s.instances[k];
                    if(accept(s.label(i.id)))
                        self(self,i.root,point(i.inv,p),vector(i.inv,v),i.id);
                    continue;
                }
                const auto& t=s.tris[k];
                V3 h=cross(v,t.e2),r=p-t.a,q=cross(r,t.e1);
                float det=dot(h,t.e1);
                if(fabsf(det)<1.e-10f) continue;
                float a=dot(h,r)/det,b=dot(q,v)/det;
                if(a<0||b<0||a+b>1) continue;
                float distance=dot(q,t.e2)/det;
                if(distance>0&&distance<best) {best=distance;id=inst;}
            }
        };
        visit(visit,0,eye,d,NONE);
    }
};
}
