#include "scene.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace polis;

namespace {
struct Site {
    V3 p;
    float highest=-100,cloth=1e5f,clothTop=-100;
    std::string label,feature;
    float top=.0f,inner=.0f,first=100;
};

template<class F>
void visit(const Scene& s,unsigned root,const F& inspect) {
    const auto& node=s.blas[root];
    if(!node.count) {
        visit(s,node.first,inspect);
        visit(s,node.first+1,inspect);
        return;
    }
    for(unsigned k=node.first;k<node.first+node.count;k++) inspect(s.tris[k]);
}
float radius(V3 v) { return hypotf(v.x,v.z); }
}

int main(int argc,char**argv) {
    if(argc!=2) {std::puts("usage: vegetation_lanes SCENE.bin");return 2;}
    auto s=Scene::load(argv[1]);
    std::vector<Site> plots;
    float over=-100;
    float wood=1e5f,south=1e5f;
    std::string structure;
    // Moving foliage is tested over its full angular sweep by POLIS_BOTANY.
    // Check the permanent wood first and collect each trunk origin.
    for(auto& i:s.instances) {
        auto name=s.label(i.id);
        if(name!="vegetation.lane"&&name!="vegetation.potter") continue;
        const auto& bounds=s.blas[i.root];
        if(bounds.lo.y>-.75f||bounds.hi.y<1.62f) continue;
        auto a=inverse(i.inv);
        if(name=="vegetation.potter") {
            visit(s,i.root,[&](auto& tri) {
                V3 v=point(a,tri.a),w=v+vector(a,tri.e1),u=v+vector(a,tri.e2);
                V3 mn=minv(v,minv(w,u)),mx=maxv(v,maxv(w,u));
                if(mx.z>=17.05f) south=std::min(south,mn.y);
                V3 dist{std::max(0.f,mn.x-104.098f),std::max(0.f,mn.y-24.4f),
                        std::max({0.f,mn.z-16.35f,16.35f-mx.z})};
                wood=std::min(wood,length(dist));
            });
            continue;
        }
        Site t{};
        t.p=a.p;
        visit(s,i.root,[&](auto& tri) {
            V3 v=vector(a,tri.a),w=v+vector(a,tri.e1),u=v+vector(a,tri.e2);
            float h=std::min({v.y,w.y,u.y});
            float r=std::max({radius(v),radius(w),radius(u)});
            t.top=std::max(t.top,r);
            if(h<1) t.inner=std::max(t.inner,r);
            if(r>.385f) t.first=std::min(t.first,h);
        });
        plots.push_back(t);
    }
    for(auto& i:s.instances) {
        auto name=s.label(i.id);
        if(name.starts_with("vegetation.")||name.starts_with("understory.")||
           name.starts_with("terrain.")) continue;
        auto a=inverse(i.inv);
        auto b=s.blas[i.root];
        auto c=point(a,(b.hi+b.lo)*.5f);
        V3 r=(b.hi-b.lo)*.5f;
        auto half=maxv(a.x,-a.x)*r.x+maxv(a.y,-a.y)*r.y+maxv(a.z,-a.z)*r.z;
        V3 hi=c+half,lo=c-half;
        if(hi.x<-88||lo.x>125||hi.z<10||lo.z>140) continue;
        if(name.starts_with("potters.")&&hi.x>=100.8f&&lo.x<=107.23f&&hi.z>=17.05f&&lo.z<=19.75f&&hi.y>over) {
            visit(s,i.root,[&](auto& tri) {
                V3 v=point(a,tri.a),w=v+vector(a,tri.e1),u=v+vector(a,tri.e2);
                V3 mn=minv(v,minv(w,u)),mx=maxv(v,maxv(w,u));
                if(mx.x>=100.8f&&mn.x<=107.23f&&mx.z>=17.05f&&mn.z<=19.75f&&mx.y>over) {
                    over=mx.y;
                    structure=name;
                }
            });
        }
        for(auto& t:plots) {
            V3 d=c-t.p;
            float dx=std::max(0.f,fabsf(d.x)-half.x),dz=std::max(0.f,fabsf(d.z)-half.z);
            if(dx>2.5f||dz>2.5f||lo.y>t.p.y+15) continue;
            float dist=hypotf(dx,dz),height=hi.y-t.p.y;
            if(dist<.385f&&height>.05f) t.label=name;
            if(dist<2.5f&&height>t.highest) {t.highest=height;t.feature=name;}
        }
    }
    // The longest yard gust lasts 5.32 seconds. Include all the moving
    // strips when checking the vertical as well as horizontal interval.
    // The peak of the moving foliage is tested by the scene survey.
    for(auto& i:s.instances) {
        auto label=s.label(i.id);
        if(!label.starts_with("cloth.")) continue;
        const auto& b=s.blas[i.root];
        V3 extent=(b.hi-b.lo)*.5f;
        for(int tick=0;tick<=540;tick++) {
            s.time=tick*.01f;
            auto wet=s.placementInstance(i.id);
            auto a=inverse(wet.inv);
            V3 c=point(a,(b.hi+b.lo)*.5f);
            V3 half=maxv(a.x,-a.x)*extent.x+maxv(a.y,-a.y)*extent.y+maxv(a.z,-a.z)*extent.z+
                    maxv(wet.velocity,-wet.velocity)*(.5f*s.shutter);
            for(auto& p:plots) {
                V3 diff=c-p.p;
                float x=std::max(0.f,fabsf(diff.x)-half.x),z=std::max(0.f,fabsf(diff.z)-half.z);
                float r=hypotf(x,z);
                p.cloth=std::min(p.cloth,r);
                if(r<3.1f) p.clothTop=std::max(p.clothTop,diff.y+half.y);
            }
        }
    }
    int ok=0;
    for(auto& t:plots) {
        bool pass=t.label.empty()&&t.inner<.385f&&t.highest<t.first-.12f&&t.top<2.5f&&
                  t.cloth>2.56f&&t.clothTop<t.first-.31f;
        std::printf("%s %7.2f %7.2f %7.2f %s top %.3f %s cloth %.3f wood %.3f first %.3f spread %.3f\n",
            pass?"ok":"?",t.p.x,t.p.y,t.p.z,t.label.c_str(),t.highest,t.feature.c_str(),t.cloth,t.inner,t.first,t.top);
        if(t.clothTop>-99) std::printf("    Highest cloth in 3.1 m %.3f m above soil.\n",t.clothTop);
        ok+=pass;
    }
    std::printf("Workshop Z 17.05 through 19.75 top Y %.3f at %s, vertical clearance %.3f m.\n",
                over,structure.c_str(),24.85f-over);
    std::printf("%d of %zu tree clearances.\n",ok,plots.size());
    std::printf("Permanent wood to line and posts %.4f m. Lowest southern bough Y %.3f.\n",wood,south);
    return plots.empty()||ok!=int(plots.size())||over>=24.85f||wood<.5f||south<24.85f;
}
