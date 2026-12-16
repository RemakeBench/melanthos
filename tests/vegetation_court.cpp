#include "scene.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace polis;

namespace {
struct Court {
    V3 p;
    float above=-1,near=-1,core=-1,line=1e5;
    float lower=0,middle=0,upper=0;
    std::string roof,wall,base;
};

template<class F>
void triangles(const Scene& s,unsigned root,const F& inspect) {
    const auto& node=s.blas[root];
    if(!node.count) {
        triangles(s,node.first,inspect);
        triangles(s,node.first+1,inspect);
        return;
    }
    for(unsigned k=node.first;k<node.first+node.count;k++) inspect(s.tris[k]);
}
}

int main(int argc,char** argv) {
    if(argc!=2) {std::puts("usage: vegetation_court SCENE.bin");return 2;}
    auto s=Scene::load(argv[1]);
    std::vector<Court> plots;
    // Measure the permanent wood. POLIS_BOTANY reports the bounds
    // of the separate moving shoots in the same world coordinates.
    for(const auto& i:s.instances) {
        if(s.label(i.id)!="vegetation.court") continue;
        auto b=s.blas[i.root];
        if(b.lo.y>-.75f||b.hi.y<1.62f) continue;
        auto a=inverse(i.inv);
        Court plot{};
        plot.p=a.p;
        triangles(s,i.root,[&](const Tri& t) {
            float h=100,r=0;
            for(V3 v:{t.a,t.a+t.e1,t.a+t.e2}) {
                V3 q=vector(a,v);
                r=std::max(r,hypotf(q.x,q.z));
                h=std::min(h,q.y);
            }
            if(h<3.5f) plot.lower=std::max(plot.lower,r);
            if(h<6.1f) plot.middle=std::max(plot.middle,r);
            plot.upper=std::max(plot.upper,r);
        });
        plots.push_back(plot);
    }
    for(const auto& i:s.instances) {
        auto name=s.label(i.id);
        if(name.starts_with("vegetation.")) continue;
        auto a=inverse(i.inv);
        auto b=s.blas[i.root];
        auto c=point(a,(b.hi+b.lo)*.5f);
        V3 r=(b.hi-b.lo)*.5f;
        auto half=maxv(a.x,-a.x)*r.x+maxv(a.y,-a.y)*r.y+maxv(a.z,-a.z)*r.z;
        if(name.starts_with("cloth.")) {
            // Include the full gust, including shutter expansion, at
            // 10 ms intervals. Bound each line and each garment separately.
            V3 lo=c-half,hi=c+half;
            for(int tick=0;tick<=540;tick++) {
                s.time=.01f*tick;
                Instance wet=s.placementInstance(i.id);
                auto p=inverse(wet.inv);
                V3 mid=point(p,(b.hi+b.lo)*.5f);
                V3 span=maxv(p.x,-p.x)*r.x+maxv(p.y,-p.y)*r.y+maxv(p.z,-p.z)*r.z+
                        maxv(wet.velocity,-wet.velocity)*(.5f*s.shutter);
                lo=minv(lo,mid-span);hi=maxv(hi,mid+span);
            }
            c=(lo+hi)*.5f;
            half=(hi-lo)*.5f;
        }
        for(auto& q:plots) {
            V3 diff=c-q.p;
            float top=diff.y+half.y;
            float x=std::max(fabsf(diff.x)-half.x,0.f),z=std::max(fabsf(diff.z)-half.z,0.f);
            if(name.starts_with("cloth.")) q.line=std::min(q.line,hypotf(x,z));
            if(top<q.core||diff.y-half.y>13.5f) continue;
            float d=x*x+z*z;
            if(d<6.25f&&top>q.above) {q.above=top;q.roof=name;}
            if(d<2.25f&&top>q.near) {q.near=top;q.wall=name;}
            if(d>=.2601f||top<=q.core) continue;
            if(name!="terrain.polis") {q.core=top;q.base=name;continue;}
            // Terrain patches straddle multiple grades. Check the local
            // triangles for the level underneath the planting ring.
            triangles(s,i.root,[&](const Tri& t) {
                V3 lo(1e5f),hi(-1e5f);
                for(V3 v:{t.a,t.a+t.e1,t.a+t.e2}) {
                    V3 p=point(a,v)-q.p;
                    lo=minv(lo,p);hi=maxv(hi,p);
                }
                if(hypotf(clamp(0.f,lo.x,hi.x),clamp(0.f,lo.z,hi.z))<.51f&&hi.y>q.core) {
                    q.core=hi.y;q.base=name;
                }
            });
        }
    }
    size_t ok=0;
    for(auto& q:plots) {
        bool good=q.above<5.581f&&q.near<3.5f&&q.core<.11f&&q.line>3.3f&&
                  q.lower<.51f&&q.middle<1.5f&&q.upper<2.5f;
        ok+=good;
        std::printf("%s %7.2f %7.2f %7.2f core %.3f %s middle %.3f %s outer %.3f %s "
                    "cloth %.3f bole %.3f %.3f %.3f\n",good?"ok":"?",q.p.x,q.p.y,q.p.z,
                    q.core,q.base.c_str(),q.near,q.wall.c_str(),q.above,q.roof.c_str(),
                    q.line,q.lower,q.middle,q.upper);
    }
    std::printf("%zu of %zu crowns.\n",ok,plots.size());
    return plots.empty()||ok!=plots.size();
}
